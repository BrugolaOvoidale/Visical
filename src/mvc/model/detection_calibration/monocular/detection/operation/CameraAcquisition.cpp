#include "CameraAcquisition.hpp"
#include <camera/CameraStarterMessages.hpp>


CameraAcquisition::CameraAcquisition(
    const std::shared_ptr<CameraManager>& cameraManager,
    const std::shared_ptr<DetectionSession>& session,
    const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
    const std::shared_ptr<LiveDetectionBuffer>& liveBuffer,
    const std::shared_ptr<AutoCaptureService>& autoCapture,
    const std::shared_ptr<IDetectionEvents>& events,
    TaskPoster post,
    Hooks hooks,
    const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger),
    cameraManager_(std::move(cameraManager)),
    session_(session),
    pipelines_(pipelines),
    liveBuffer_(liveBuffer),
    autoCapture_(autoCapture),
    events_(events),
    post_(std::move(post)),
    hooks_(std::move(hooks)),
    starter_(std::make_unique<CameraStarter>())
{
    starter_->subscribe(MSG_SYNCED_CAMERAS_SUCCESS, &CameraAcquisition::onCamerasSynced, this);
    starter_->subscribe(MSG_SYNCED_CAMERAS_FAIL, &CameraAcquisition::onSyncFailed, this);
}

CameraAcquisition::~CameraAcquisition() = default;

/////////////////////////////////////////////////////

TaskEnqueueResult CameraAcquisition::startLive(const std::string& cameraId)
{
    std::optional<ICameraProxy> camera;
    TaskEnqueueResult lookup = connectedCamera(cameraId, camera);
    if (lookup.getStatus() == TaskEnqueueResult::Status::REJECTED)
        return lookup;

    camera->messageDispatcher().subscribe(MSG_STOP_GRABBING, &CameraAcquisition::onStopGrab, this);

    TaskEnqueueResult res = starter_->start(std::move(camera.value()), 5000);

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        detachStopGrabHandler(cameraId);
        session_->abortStart();
    }
    else if (res.getStatus() == TaskEnqueueResult::Status::ALREADY_DONE)
    {
        camerasSynced();    // Camera was already grabbing: go straight to the loop
    }

    return res;
}

TaskEnqueueResult CameraAcquisition::takeSnapshot(const std::string& cameraId)
{
    std::optional<ICameraProxy> camera;
    TaskEnqueueResult lookup = connectedCamera(cameraId, camera);
    if (lookup.getStatus() == TaskEnqueueResult::Status::REJECTED)
        return lookup;

    if (camera->isGrabbing())
        return hooks_.submitSnapshot(camera->getLatestFrame());

    return camera->takeSnapshot(&CameraAcquisition::onSnapshot, this, 5000);
}

/////////////////////////////////////////////////////

TaskEnqueueResult CameraAcquisition::connectedCamera(
    const std::string& cameraId,
    std::optional<ICameraProxy>& camera) const
{
    camera = cameraManager_->getCameraProxy(cameraId);

    if (!camera)
        return { TaskEnqueueResult::Status::REJECTED, { "Camera " + cameraId + " not found in camera manager", Log::Level::ERR } };

    if (!camera->isConnected())
        return { TaskEnqueueResult::Status::REJECTED, { "Camera is not connected", Log::Level::ERR } };

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult CameraAcquisition::beginLiveLoop(const std::string& cameraId)
{
    std::optional<ICameraProxy> camera = cameraManager_->getCameraProxy(cameraId);
    if (!camera)
        return { TaskEnqueueResult::Status::REJECTED, { "Camera " + cameraId + " not found in camera manager", Log::Level::ERR } };

    const std::shared_ptr<const DetectionSessionConfig> config = session_->config();
    if (!config)
        return { TaskEnqueueResult::Status::REJECTED, { "No active detection session", Log::Level::ERR } };

    std::string error;
    TaskResultP<std::shared_ptr<DetectionPipeline>> pipeline = pipelines_->create(*config);
    if (!pipeline.isSuccess())
        return { TaskEnqueueResult::Status::REJECTED, { error, Log::Level::ERR } };

    auto loop = std::make_shared<LiveLoop>(LiveLoop{ std::move(camera.value()), pipeline.takePayload(), std::nullopt });

    events_->liveTaskPending();

    post_([this, loop]
        {
            session_->markStarted();
            loop->sessionOn = session_->beginActivity();

            events_->liveTaskStarted();

            scheduleNext(loop);
        });

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void CameraAcquisition::liveStep(const std::shared_ptr<LiveLoop>& loop)
{
    const std::shared_ptr<const CvImage> frame = loop->camera.getLatestFrame();

    if (frame)
        processLiveFrame(*loop, frame);

    scheduleNext(loop);
}

void CameraAcquisition::processLiveFrame(LiveLoop& loop, const std::shared_ptr<const CvImage>& frame)
{
    const DetectionOutcome outcome = loop.pipeline->run(*frame);

    if (!outcome.ok())
    {
        updateLogs(outcome.toLog());   // Live keeps going on per-frame failures
        return;
    }

    if (session_->stopRequested())
        return;

    if (autoCapture_->enabled())
        autoCapture_->tryCapture(outcome.board, frame);

    liveBuffer_->push(std::make_shared<DetectionResultLive>(outcome.board), frame);
}

void CameraAcquisition::scheduleNext(const std::shared_ptr<LiveLoop>& loop)
{
    if (!session_->stopRequested())
        post_([this, loop] { liveStep(loop); });
    else
        finalizeLoop(*loop);
}

void CameraAcquisition::finalizeLoop(LiveLoop& loop)
{
    TaskEnqueueResult stopGrab;
    if (loop.camera.isGrabbing())
        stopGrab = loop.camera.stopGrab();

    liveBuffer_->clearBuffer();
    session_->clearStopRequest();
    loop.sessionOn.reset();

    events_->liveTaskSucceeded();
    updateLogs(std::move(stopGrab.takeLogs()));
}

//
void CameraAcquisition::camerasSynced()
{
    const std::optional<std::string> cameraId = session_->cameraId();

    TaskEnqueueResult res = cameraId.has_value()
        ? beginLiveLoop(cameraId.value())
        : TaskEnqueueResult{ TaskEnqueueResult::Status::REJECTED, { "No active detection session", Log::Level::ERR } };

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        session_->abortStart();
        events_->liveTaskRejected(std::move(res));
    }
}

void CameraAcquisition::onCamerasSynced(const Message& message)
{
    post_([this] { camerasSynced(); });
    updateLogsMessage(message);
}

//
void CameraAcquisition::syncFailed(const Message& message)
{
    session_->abortStart();
    updateLogsMessage(message);
    events_->liveTaskRejected({ TaskEnqueueResult::Status::REJECTED, { "Failed to start camera grab", Log::Level::ERR } });
}

void CameraAcquisition::onSyncFailed(const Message& message)
{
    post_([this, message] { syncFailed(message); });
}

//
void CameraAcquisition::snapshotTaken(const TaskResultP<std::shared_ptr<const CvImage>>& result)
{
    if (result.isSuccess())
    {
        TaskEnqueueResult res = hooks_.submitSnapshot(result.getPayload());
        if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
        {
            session_->abortStart();
            events_->snapshotTaskRejected(std::move(res));
        }
    }
    else
    {
        session_->abortStart();
        events_->snapshotTaskRejected({ TaskEnqueueResult::Status::REJECTED, { "Failed to take camera snapshot", Log::Level::ERR } });
    }

    updateLogs(result.getLogs());
}

void CameraAcquisition::onSnapshot(const TaskResultP<std::shared_ptr<const CvImage>>& result)
{
    post_([this, result] { snapshotTaken(result); });
}

//
void CameraAcquisition::detachStopGrabHandler(const std::string& cameraId)
{
    std::optional<ICameraProxy> camera = cameraManager_->getCameraProxy(cameraId);
    if (camera)
        camera->messageDispatcher().unsubscribe(MSG_STOP_GRABBING, &CameraAcquisition::onStopGrab, this);
}

void CameraAcquisition::handleStopGrab(const MessageTask& message, bool requestedByUs)
{
    // An external module stopped the camera: make our live session follow.
    if (!requestedByUs)
        session_->requestStop();     // Nothing fatal can come back

    const MessageTaskBody& body = message.body();
    const auto status = body.status();

    if (status == MessageTaskBody::TaskStatus::SUCCESS || status == MessageTaskBody::TaskStatus::FAIL)
        detachStopGrabHandler(body.context().getAttribute<std::string>(CAM_SERIAL));

    if (requestedByUs)
        updateLogsMessage(message);
}

void CameraAcquisition::onStopGrab(const MessageTask& message)
{
    // Decided NOW (at message time): did *we* ask for this stop?
    const bool requestedByUs = session_->stopRequested();
    post_([this, message, requestedByUs] { handleStopGrab(message, requestedByUs); });
}