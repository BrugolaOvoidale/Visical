#include "LiveSetLoop.hpp"
#include <UtilityFunctions.hpp>
#include <camera/CameraStarterMessages.hpp>
#include <frame_set/FrameSynchronizerMessages.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/EvaluatedBoard.hpp>
#include "frame_set_sequence/plugins/RigFOVCoverageCheck/RigFOVCoverageCheck.hpp"
#include "frame_set_sequence/plugins/ConnectivityCheck/ConnectivityCheck.hpp"


/**
 * @brief Pure decision rule: does adding a board make the sequence evaluation
 * meaningfully better?
 */
static bool accepts(
    const std::shared_ptr<EvaluatedFrameSetSequence>& previous,
    const std::shared_ptr<EvaluatedFrameSetSequence>& candidate)
{
    constexpr double MIN_PROGRESS = 0.01;

    const std::vector<std::shared_ptr<PluginResult>>& oldAssessments = previous->assessments();

    auto previousOf = [&](const std::shared_ptr<PluginResult>& current) -> std::shared_ptr<PluginResult>
        {
            const auto found = std::find_if(
                oldAssessments.begin(), oldAssessments.end(),
                [&](const auto& c) { return c->plugin()->id() == current->plugin()->id(); }
            );

            return found != oldAssessments.end() ? *found : nullptr;
        };

    bool onlyConnectivityChanged = true;
    bool hasProgress = false;
    bool connectivityGotBetter = false;

    for (const auto& current : candidate->assessments())
    {
        const std::shared_ptr<PluginResult> before = previousOf(current);
        if (!before)
            continue;

        const bool wasNotOk = before->severity() != EvaluationSeverity::OK;
        const bool isNotOk = current->severity() != EvaluationSeverity::OK;

        if (current->plugin()->id() == ConnectivityCheck::ID)
        {
            if (wasNotOk)
                connectivityGotBetter = current->score() > before->score();

            continue;
        }

        if (isNotOk)
            onlyConnectivityChanged = false;

        if (wasNotOk && current->score() - before->score() > MIN_PROGRESS)
        {
            hasProgress = true;
        }
        else if (current->plugin()->id() == RigFOVCoverageCheck::ID) // RigFOVCoverageCheck need to bootstrap
        {
            const std::vector<RigFOVCoverageCheckDebug::PairCoverage>& beforePairs =
                std::static_pointer_cast<RigFOVCoverageCheckDebug>(before->debugResult())->pairs();
            const std::vector<RigFOVCoverageCheckDebug::PairCoverage>& currentPairs =
                std::static_pointer_cast<RigFOVCoverageCheckDebug>(current->debugResult())->pairs();

            if (currentPairs.size() > beforePairs.size())
            {
                hasProgress = true;
            }
            else
            {
                for (const auto& cP : currentPairs)
                {
                    auto beforePIt = std::find_if(
                        beforePairs.begin(), beforePairs.end(),
                        [&](const RigFOVCoverageCheckDebug::PairCoverage& bP) { return bP.A.cameraId == cP.A.cameraId && bP.B.cameraId == cP.B.cameraId; }
                    );

                    if (beforePIt != beforePairs.end())
                    {
                        if (!beforePIt->bootstrapped && cP.sharedFrameSets > beforePIt->sharedFrameSets)
                        {
                            hasProgress = true;

                            break;
                        }
                    }
                }
            }
        }
    }

    return hasProgress || (onlyConnectivityChanged && connectivityGotBetter);
}

///////////////////////////////////////////////////

LiveSetLoop::LiveSetLoop(
    SetLoopContext context,
    std::shared_ptr<CameraManager> cameraManager,
    const std::shared_ptr<LiveFrameSetBuffer>& liveBuffer,
    const std::atomic<bool>& autoCapture,
    const std::shared_ptr<Logger>& logger)
    :  MessageLogSink(logger),
    ctx_(std::move(context)),
    cameraManager_(std::move(cameraManager)),
    liveBuffer_(liveBuffer),
    autoCapture_(autoCapture),
    starter_(std::make_unique<CameraStarter>())
{
    starter_->subscribe(MSG_SYNCED_CAMERAS_SUCCESS, &LiveSetLoop::onCamerasSynced, this);
    starter_->subscribe(MSG_SYNCED_CAMERAS_FAIL, &LiveSetLoop::onSyncFailed, this);

    frameSynchronizer_.setTolerance(std::chrono::milliseconds(10));
}

LiveSetLoop::~LiveSetLoop() = default;

///////////////////////////////////////////////////

TaskEnqueueResult LiveSetLoop::start(
    const std::vector<std::string>& cameraIds,
    bool snap)
{
    cameras_.clear();
    cameras_.reserve(cameraIds.size());
    snap_ = snap;

    for (const auto& camId : cameraIds)
    {
        std::optional<ICameraProxy> cam = cameraManager_->getCameraProxy(camId);
        if (!cam)
        {
            cameras_.clear();
            return { TaskEnqueueResult::Status::REJECTED, { "Camera " + camId + " not found in camera manager", Log::Level::ERR } };
        }

        cameras_.push_back(std::move(cam.value()));
    }

    TaskEnqueueResult res = starter_->start(cameras_, 5000);

    if (res.getStatus() == TaskEnqueueResult::Status::ALREADY_DONE)
        camerasSynced();    // Cameras were already grabbing and synchronized

    return res;
}

///////////////////////////////////////////////////

void LiveSetLoop::step(const std::shared_ptr<LoopState>& state)
{
    if (!ctx_.collector->allFilled())
    {
        scheduleNext(state);
        return;
    }

    if (state->snap)
    {
        snapStep();

        ctx_.session->requestStop();
    }
    else
    {
        liveStep();
    }

    scheduleNext(state);
}

void LiveSetLoop::liveStep()
{
    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results = ctx_.collector->drain();

    if (!results.empty())
    {
        const std::shared_ptr<EvaluatedFrameSet> evalSet = ctx_.assembler->evaluate(
            std::make_shared<DetectionFrameSetResult>(ctx_.currentFrameSet->get(), std::move(results), DetectionResult::Source::CAMERA_LIVE)
        );

        if (autoCapture_.load())
            tryCapture(evalSet);

        liveBuffer_->push(evalSet);
    }
}

void LiveSetLoop::snapStep()
{
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results = ctx_.collector->drain();

    if (!results.empty())
    {
        const std::shared_ptr<EvaluatedFrameSet> evalSet = ctx_.assembler->evaluate(
            std::make_shared<DetectionFrameSetResult>(ctx_.currentFrameSet->get(), std::move(results), DetectionResult::Source::CAMERA_SNAPSHOT)
        );

        const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& r = evalSet->object()->frameSet();

        for (const auto& [camId, detection] : r)
        {
            if (const auto model = ctx_.detectors->get(camId))
            {
                model->promoteToSnapshot(detection->id());
            }
        }

        ctx_.repository->insert(evalSet);
        ctx_.sequence->reEvaluateAll();
    }
}

bool LiveSetLoop::tryCapture(const std::shared_ptr<EvaluatedFrameSet>& evalSet) const
{
    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& results = evalSet->object()->frameSet();

    // A frame set with a failed camera is never "good enough" to be captured.
    if (results.size() != ctx_.detectors->size())
        return false;

    for (const auto& [_, detection] : results)
    {
        if (detection->evaluatedBoard()->status() != EvaluatedBoard::Status::GOOD)
            return false;
    }

    const std::shared_ptr<EvaluatedFrameSetSequence> previous = ctx_.sequence->latest();
    if (previous && previous->status() == EvaluatedFrameSetSequence::Status::GOOD)
        return false;   // Nothing left to gain

    const std::shared_ptr<EvaluatedFrameSetSequence> candidate = ctx_.sequence->evaluateWithCandidate(evalSet);

    if (previous && !accepts(previous, candidate))
        return false;

    std::unordered_map<std::string, DetectionMap::Id> detectorsMap;
    detectorsMap.reserve(results.size());

    for (const auto& [camId, detection] : results)
    {
        if (const auto model = ctx_.detectors->get(camId))
        {
            detectorsMap.emplace(
                camId,
                model->promoteToSnapshot(detection->id()).value()   // Detection is pinned, so it is guranteed
            );
        }
    }

    auto snapRes = std::make_shared<DetectionFrameSetResult>(
        evalSet->object()->frameSetMetadata(),
        evalSet->object()->frameSet(),
        DetectionResult::Source::CAMERA_SNAPSHOT
    );
    ctx_.repository->insert(std::make_shared<EvaluatedFrameSet>(snapRes, evalSet->assessments()));
    ctx_.sequence->store(candidate);

    return true;
}

void LiveSetLoop::scheduleNext(const std::shared_ptr<LoopState>& state)
{
    if (!ctx_.session->stopRequested())
        ctx_.post([this, state] { step(state); });
    else
        finalize(*state);
}

void LiveSetLoop::finalize(LoopState& state)
{
    frameSynchronizer_.unsubscribe(MSG_FRAME_SET_READY, &LiveSetLoop::onSyncedFrameSet, this);
    frameSynchronizer_.stop();
    //frameSynchronizer_.clearBuffer();

    // Our own stop must not be mistaken for a camera failure.
    detachStopGrabHandlers();

    std::vector<Log> exitLogs;
    for (auto& cam : cameras_)
    {
        if (cam.isGrabbing())
        {
            TaskEnqueueResult stopCamGrab = cam.stopGrab();
            UtilityFunctions::moveInto(stopCamGrab.takeLogs(), exitLogs);
        }
    }

    liveBuffer_->clear();
    ctx_.collector->clear();

    ctx_.session->clearStopRequest();
    state.sessionOn.reset();

    if (!abnormalStop_.exchange(false))
        ctx_.events->liveSetSucceeded();
    else
        ctx_.events->liveSetFailed(Log("Some errors forced stop the Live process"));

    updateLogs(std::move(exitLogs));
}

//
void LiveSetLoop::camerasSynced()
{
    ctx_.events->liveSetPending();

    ctx_.post([this]
        {
            ctx_.events->liveSetStarted();

            ctx_.session->markStarted();

            auto state = std::make_shared<LoopState>();
            state->sessionOn = ctx_.session->beginActivity();
            state->snap = snap_;

            for (const auto& cam : cameras_)
            {
                cam.messageDispatcher().subscribe(MSG_STOP_GRABBING, &LiveSetLoop::onCameraStopGrab, this)
                    .filterBy([](const MessageTask& msg) { return msg.body().status() == MessageTaskBody::TaskStatus::PENDING; });
            }

            scheduleNext(state);
        });

    frameSynchronizer_.subscribe(MSG_FRAME_SET_READY, &LiveSetLoop::onSyncedFrameSet, this);
    frameSynchronizer_.start(cameras_);
}

void LiveSetLoop::onCamerasSynced(const Message& message)
{
    ctx_.post([this] { camerasSynced(); });

    updateLogsMessage(message);
}

//
void LiveSetLoop::syncFailed(const Message& message)
{
    ctx_.session->abortStart();

    updateLogsMessage(message);

    ctx_.events->liveSetRejected(Log("Failed to synchronize cameras", Log::Level::ERR));
}

void LiveSetLoop::onSyncFailed(const Message& message)
{
    ctx_.post([this, message] { syncFailed(message); });
}

//
void LiveSetLoop::syncedFrameSet(const MessageP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>& message)
{
    // Still busy with the previous frame set: drop this one.
    if (ctx_.collector->anyFilled())
        return;

    const auto detectors = ctx_.detectors->all();
    for (const auto& model : detectors)
    {
        if (model->isSessionOn() || model->isStartingSession())
            return;
    }

    const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet = message.body().getPayload();

    ctx_.currentFrameSet->set(std::make_shared<FrameSetMetadata>(frameSet->metadata()));

    for (const auto& camId : ctx_.detectors->cameraIds())
    {
        const auto model = ctx_.detectors->get(camId);
        if (!model)
            continue;

        TaskEnqueueResult res = model->startCameraSession(camId, frameSet);

        if (res.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
        {
            // This camera will not answer for this frame set: do not wait for it.
            updateLogs(res.takeLogs());

            ctx_.collector->fill(camId, nullptr);
        }
    }
}

void LiveSetLoop::onSyncedFrameSet(const MessageP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>& message)
{
    ctx_.post([this, message] { syncedFrameSet(message); });
}

//
void LiveSetLoop::detachStopGrabHandlers()
{
    for (const auto& cam : cameras_)
        cam.messageDispatcher().unsubscribe(MSG_STOP_GRABBING, &LiveSetLoop::onCameraStopGrab, this);
}

void LiveSetLoop::cameraStopGrab(const MessageTask& message)
{
    abnormalStop_.store(true);

    if (ctx_.session->requestStop().getStatus() == TaskEnqueueResult::Status::NO_ERRORS)
        ctx_.detectors->stopAll();

    updateLogs(Log(
        "Camera " + message.body().context().getAttribute<std::string>(CAM_SERIAL) + " abnormally stopped its acquisition"
    ));
}

void LiveSetLoop::onCameraStopGrab(const MessageTask& message)
{
    detachStopGrabHandlers();

    // We asked for it ourselves: not abnormal.
    if (ctx_.session->stopRequested())
        return;

    ctx_.post([this, message] { cameraStopGrab(message); });
}