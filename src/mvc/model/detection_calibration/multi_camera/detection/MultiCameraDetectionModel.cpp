#include "MultiCameraDetectionModel.hpp"
#include <format>
#include <camera_manager/CameraManager.hpp>
#include <shared_object/SharedObject.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionParameterSchema.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionSession.hpp>
#include "MultiCameraDetectionModelMessages.hpp"
#include "frame_set/FrameSetPlugins.hpp"
#include "frame_set_sequence/FrameSetSequencePlugins.hpp"
#include "CurrentFrameSet.hpp"
#include "DetectorPool.hpp"
#include "FrameSetAssembler.hpp"
#include "FrameSetCollector.hpp"
#include "FrameSetReconciler.hpp"
#include "FrameSetReevaluator.hpp"
#include "FrameSetRepository.hpp"
#include "FrameSetSequenceService.hpp"
#include "ImageSetLoop.hpp"
#include "LiveFrameSetBuffer.hpp"
#include "LiveSetLoop.hpp"
#include "RemovalCascadeTracker.hpp"


/** The ONLY place where multi-camera events become messages/logs. */
class MultiCameraDetectionModel::ModelEvents final : public IMultiCameraEvents
{
public:
    explicit ModelEvents(MultiCameraDetectionModel& model) : model_(model) {}

    void frameSetStored(const EvaluatedFrameSetMap::Entry& e) override
    { model_.publish(MessageBodyP<EvaluatedFrameSetMap::Entry>(MSG_FRAME_SET_STORED, e)); }

    void frameSetUpdated(const EvaluatedFrameSetMap::Entry& e) override
    { model_.publish(MessageBodyP<EvaluatedFrameSetMap::Entry>(MSG_FRAME_SET_UPDATED, e)); }

    void frameSetRemoved(const EvaluatedFrameSetMap::Entry& e) override
    { model_.publish(MessageBodyP<EvaluatedFrameSetMap::Entry>(MSG_FRAME_SET_REMOVED, e)); }

    void sequenceReevaluated(const std::shared_ptr<EvaluatedFrameSetSequence>& s) override
    { model_.publish(MessageBodyP<std::shared_ptr<EvaluatedFrameSetSequence>>(MSG_FRAME_SET_SEQUENCE_REEVALUATED, s)); }

    void sessionCleared() override { model_.publish(MessageBody(MSG_SESSION_CLEARED)); }

    void imageSetPending() override   { model_.publish(MessageTaskBody::pending(MSG_SET_FROM_IMAGES)); }
    void imageSetStarted() override   { model_.publish(MessageTaskBody::started(MSG_SET_FROM_IMAGES)); }
    void imageSetSucceeded() override { model_.publish(MessageTaskBody::success(MSG_SET_FROM_IMAGES)); }

    void liveSetPending() override   { model_.publish(MessageTaskBody::pending(MSG_SET_FROM_LIVE)); }
    void liveSetStarted() override   { model_.publish(MessageTaskBody::started(MSG_SET_FROM_LIVE)); }
    void liveSetSucceeded() override { model_.publish(MessageTaskBody::success(MSG_SET_FROM_LIVE)); }

    void liveSetFailed(const Log& reason) override
    { model_.publish(MessageTaskBody::fail(MSG_SET_FROM_LIVE, { reason })); }

    void liveSetRejected(const Log& reason) override
    { model_.publish(MessageTaskBody::rejected(MSG_SET_FROM_LIVE, { reason })); }

private:
    MultiCameraDetectionModel& model_;
};


static TaskResult unknownDetector(SourceId sourceId)
{
    return { false, Log(std::format("Detector with SourceId {} does not exists", sourceId.get()), Log::Level::ERR) };
}

///////////////////////////////////////////////////////////////////////////////

MultiCameraDetectionModel::MultiCameraDetectionModel(
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<Logger>& logger)
    : CalibrationStageModel(
        std::make_shared<Evaluator<std::shared_ptr<DetectionFrameSetResult>>>(),
        std::make_shared<Evaluator<RigSequence>>(),
        logger),
      cameraManager_(cameraManager),
      rig_(rig),
      boardGeometry_(boardGeometry)
{
    if (!cameraManager)
    {
        throw std::invalid_argument("cameraManager is nullptr");
    }

    init();
}

MultiCameraDetectionModel::~MultiCameraDetectionModel() = default;

///////////////////////////////////////////////////////////////////////////////

void MultiCameraDetectionModel::shutdown()
{
    endSession();
}

TaskEnqueueResult MultiCameraDetectionModel::startFileSession(std::unordered_map<std::string, std::vector<std::string>> rig)
{
    try
    {
        validateCameraImagesRig(rig);
    }
    catch (const std::exception& ex)
    {
        return { TaskEnqueueResult::Status::REJECTED, { ex.what(), Log::Level::ERR } };
    }

    TaskEnqueueResult gate = session_->tryAcquireStart();
    if (gate.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return gate;
    }

    // A session of another kind replaces the previous one (same rule as the monocular step).
    if (session_->requiresReset(DetectionSessionType::FILE, {}))
    {
        clearSession();
    }

    session_->activate(DetectionSessionType::FILE, nullptr);
    session_->setLive(false);

    imageLoop_->begin(rig);

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraDetectionModel::startCameraSession(bool snap)
{
    TaskEnqueueResult gate = session_->tryAcquireStart();
    if (gate.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return gate;
    }

    if (session_->requiresReset(DetectionSessionType::CAMERA, {}))
    {
        clearSession();
    }

    session_->activate(DetectionSessionType::CAMERA, nullptr);
    session_->setLive(!snap);

    const Rig rig = rig_.get();
    const std::vector<std::string> cameraIds = rig.camerasIds();

    TaskEnqueueResult res = liveLoop_->start(cameraIds, snap);

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        session_->abortStart();
    }

    return res;
}

void MultiCameraDetectionModel::validateCameraImagesRig(const std::unordered_map<std::string, std::vector<std::string>>& rig) const
{
    ImageSetLoop::validate(rig, detectors_->cameraIds());
}

void MultiCameraDetectionModel::setAutoCapture(bool enabled)
{
    autoCapture_.store(enabled);
}

bool MultiCameraDetectionModel::getAutoCapture() const
{
    return autoCapture_.load();
}

TaskEnqueueResult MultiCameraDetectionModel::stopSession()
{
    TaskEnqueueResult res = session_->requestStop();

    if (res.getStatus() == TaskEnqueueResult::Status::NO_ERRORS)
    {
        detectors_->stopAll();
    }

    return res;
}

void MultiCameraDetectionModel::endSession()
{
    stopSession();
    clearSession();
}

bool MultiCameraDetectionModel::isSessionOn() const
{
    return session_->isOn();
}

bool MultiCameraDetectionModel::isLiveSession() const
{
    return session_->isLive();
}

bool MultiCameraDetectionModel::isStartingSession() const
{
    return session_->isStarting();
}

DetectionModel::SessionType MultiCameraDetectionModel::sessionType() const
{
    return session_->type();
}

Rig MultiCameraDetectionModel::getRig() const
{
    return rig_.get();
}

EvaluatedFrameSetMap::Info MultiCameraDetectionModel::detections() const
{
    return repository_->info();
}

std::optional<std::shared_ptr<EvaluatedFrameSet>> MultiCameraDetectionModel::getLiveDetectionResult(SyncedFrameSetMetadata::Id id) const
{
    return liveBuffer_->find(id);
}

std::optional<std::shared_ptr<EvaluatedFrameSet>> MultiCameraDetectionModel::getLatestLiveDetectionResult() const
{
    return liveBuffer_->latest();
}

std::shared_ptr<EvaluatedFrameSetSequence> MultiCameraDetectionModel::getEvaluatedSequence()
{
    return sequence_->latest();
}

std::optional<FrameSetMetadata::Id> MultiCameraDetectionModel::findFrameSetId(
    const std::string& cameraId,
    DetectionResult::Id toFindId) const
{
    if (!detectors_->get(cameraId))
        return std::nullopt;

    return repository_->findFrameSetId(cameraId, toFindId);
}

std::optional<FrameSetMetadata::Id> MultiCameraDetectionModel::findFrameSetId(
    const std::string& cameraId,
    DetectionMap::Id toFindId) const
{
    return reconciler_->findFrameSetId(cameraId, toFindId);
}

std::optional<EvaluatedFrameSetMap::Id> MultiCameraDetectionModel::removeDetectionResults(EvaluatedFrameSetMap::Id toRemoveId)
{
    std::shared_ptr<EvaluatedFrameSet> evalSet;
    try { evalSet = repository_->info().at(toRemoveId); }
    catch (...) { return std::nullopt; }

    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detections = evalSet->object()->frameSet();

    std::optional<EvaluatedFrameSetMap::Id> nextId = repository_->remove(toRemoveId);
    if (!nextId.has_value())
        return std::nullopt;

    // Each camera that holds a result of this set will echo its removal back.
    std::vector<std::string> expected;
    expected.reserve(detections.size());
    for (const auto& [camId, _] : detections)
        expected.push_back(camId);

    cascade_->begin(std::move(expected));

    for (const auto& [camId, detection] : detections)
    {
        if (const auto model = detectors_->get(camId))
            model->removeDetectionResults(detection->id());
    }

    return nextId;
}

std::optional<EvaluatedFrameSetMap::Id> MultiCameraDetectionModel::removeDetectionResults(FrameSetMetadata::Id toRemoveId)
{
    const std::optional<EvaluatedFrameSetMap::Id> mapId = repository_->info().findId(toRemoveId);
    if (!mapId.has_value())
        return std::nullopt;

    return removeDetectionResults(mapId.value());
}

void MultiCameraDetectionModel::removeAllDetectionsResults()
{
    repository_->clear();

    cascade_->begin(detectors_->cameraIds());

    for (const auto& model : detectors_->all())
    {
        model->removeAllDetectionsResults();
    }
}

std::optional<EvaluatedFrameSetMap::Id> MultiCameraDetectionModel::promoteToSnapshot(SyncedFrameSetMetadata::Id frameSetId)
{
    const std::optional<std::shared_ptr<EvaluatedFrameSet>> entry = liveBuffer_->find(frameSetId);
    if (!entry.has_value())
        return std::nullopt;

    for (const auto& [camId, detection] : entry->get()->object()->frameSet())
    {
        if (const auto model = detectors_->get(camId))
            model->promoteToSnapshot(detection->id());
    }

    const EvaluatedFrameSetMap::Id newId = repository_->insert(entry.value());

    reEvaluateSequence();

    return newId;
}

std::optional<DetectionModelProxy> MultiCameraDetectionModel::getDetector(const std::string& cameraId) const
{
    const auto model = detectors_->get(cameraId);
    if (!model)
        return std::nullopt;

    return DetectionModelProxy(model);
}

std::vector<DetectionModelProxy> MultiCameraDetectionModel::getAllDetectors() const
{
    std::vector<DetectionModelProxy> proxies;
    for (const auto& model : detectors_->all())
        proxies.emplace_back(model);
    return proxies;
}

void MultiCameraDetectionModel::setDefaultDetectorEntryPlugins(std::vector<DatasetEvaluationEngine::PluginDTO> plugins)
{
    defaultDetectorEntryPlugins_ = std::move(plugins);
}

void MultiCameraDetectionModel::setDefaultDetectorSequencePlugins(std::vector<DatasetEvaluationEngine::PluginDTO> plugins)
{
    defaultDetectorSequencePlugins_ = std::move(plugins);
}

std::vector<DatasetEvaluationEngine::PluginDTO> MultiCameraDetectionModel::getDefaultDetectorEntryPlugins()
{
    return defaultDetectorEntryPlugins_;
}

std::vector<DatasetEvaluationEngine::PluginDTO> MultiCameraDetectionModel::getDefaultDetectorSequencePlugins()
{
    return defaultDetectorSequencePlugins_;
}

///////////////////////////////////////////////////////////////////////////////

void MultiCameraDetectionModel::init()
{
    frameSetEval_ = std::static_pointer_cast<Evaluator<std::shared_ptr<DetectionFrameSetResult>>>(entryEvaluator());
    frameSetSeqEval_ = std::static_pointer_cast<Evaluator<RigSequence>>(sequenceEvaluator());

    const TaskPoster poster = [this](std::function<void()> task) { worker_.enqueueTask(std::move(task)); };

    events_ = std::make_shared<ModelEvents>(*this);
    session_ = std::make_shared<DetectionSession>();
    currentFrameSet_ = std::make_shared<CurrentFrameSet>();
    collector_ = std::make_shared<FrameSetCollector>();
    detectors_ = std::make_shared<DetectorPool>([this] { return createDetector(); });
    assembler_ = std::make_shared<FrameSetAssembler>(frameSetEval_, detectors_);
    repository_ = std::make_shared<FrameSetRepository>(events_, detectors_);
    sequence_ = std::make_shared<FrameSetSequenceService>(frameSetSeqEval_, repository_, detectors_, rig_, events_, poster);
    reevaluator_ = std::make_unique<FrameSetReevaluator>(repository_, assembler_);
    cascade_ = std::make_unique<RemovalCascadeTracker>(getLogger());
    reconciler_ = std::make_unique<FrameSetReconciler>(repository_, assembler_, sequence_, detectors_);

    liveBuffer_ = std::make_shared<LiveFrameSetBuffer>(
        poster,
        [this](const std::vector<std::shared_ptr<EvaluatedFrameSet>>& evicted) { unpinEvicted(evicted); }
    );

    SetLoopContext context{
        session_, detectors_, collector_, assembler_, repository_,
        sequence_, currentFrameSet_, events_, poster
    };
    imageLoop_ = std::make_unique<ImageSetLoop>(context);
    liveLoop_ = std::make_unique<LiveSetLoop>(context, cameraManager_, liveBuffer_, autoCapture_);

    createDomainParameters();

    rig_.subscribe(MSG_OBJECT_CHANGED, &MultiCameraDetectionModel::onRigChanged, this);

    rebuildDetectors(rig_.get().camerasIds());
}

void MultiCameraDetectionModel::createDomainParameters()
{
    // Same parameter catalog as the monocular step.
    std::vector<std::shared_ptr<ParameterInfo>> infos = collectDetectionParameterInfos();
    initParameters(infos);
}

std::shared_ptr<DetectionModel> MultiCameraDetectionModel::createDetector()
{
    std::shared_ptr<DetectionModel> model = DetectionModel::create(
        cameraManager_,
        rig_,
        boardGeometry_,
        getLogger()
    );

    model->setParameters(getDefaultFilteredParams());
    model->saveParameters();
    model->loadEntryPlugins(defaultDetectorEntryPlugins_);
    model->loadSequencePlugins(defaultDetectorSequencePlugins_);
    model->setAutoCapture(false);

    model->subscribe(MSG_BOARD_FROM_IMAGE, &MultiCameraDetectionModel::onBoardFromImages, this);
    model->subscribe(MSG_BOARD_FROM_LIVE, &MultiCameraDetectionModel::onBoardFromLive, this);
    model->subscribe(MSG_LIVE_BOARD_STORED, &MultiCameraDetectionModel::onStoredLiveBoard, this);
    model->subscribe(MSG_BOARD_UPDATE, &MultiCameraDetectionModel::onBoardUpdate, this);
    model->subscribe(MSG_BOARD_REMOVED, &MultiCameraDetectionModel::onBoardRemoved, this);
    model->subscribe(MSG_ALL_BOARDS_REMOVED, &MultiCameraDetectionModel::onAllBoardsRemoved, this);

    return model;
}

void MultiCameraDetectionModel::rebuildDetectors(const std::vector<std::string>& cameraIds)
{
    detectors_->rebuild(cameraIds);
    collector_->reset(cameraIds);
}

void MultiCameraDetectionModel::clearSession()
{
    repository_->clear();
    liveBuffer_->clear();
    collector_->clear();
    detectors_->endAll();
    imageLoop_->reset();
    currentFrameSet_->set(nullptr);
    session_->reset();

    events_->sessionCleared();

    sequence_->scheduleReEvaluateAll();
}

void MultiCameraDetectionModel::unpinEvicted(const std::vector<std::shared_ptr<EvaluatedFrameSet>>& evicted)
{
    for (const auto& frameSet : evicted)
    {
        for (const auto& [camId, detRes] : frameSet->object()->frameSet())
        {
            if (const auto model = detectors_->get(camId))
                model->unpin(detRes->id());
        }
    }
}

template <typename Task, typename... Args>
TaskEnqueueResult MultiCameraDetectionModel::enqueueReevaluation(Task task, Args&&... args)
{
    if (repository_->info().empty())
        return TaskEnqueueResult::Status::ALREADY_DONE;

    if (reevaluator_->isRunning())
    {
        reevaluator_->requestAnotherPass();     // Coalesce
    }
    else
    {
        enqueueMessageTask(MSG_BOARD_REEVALUATION, {}, task, this, std::forward<Args>(args)...);
    }

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraDetectionModel::reEvaluateAllEntries()
{
    return enqueueReevaluation(&MultiCameraDetectionModel::doReEvaluateAllEntries);
}

TaskEnqueueResult MultiCameraDetectionModel::reEvaluateAllEntries(const std::string& pluginId)
{
    return enqueueReevaluation(&MultiCameraDetectionModel::doReEvaluateAllEntriesSingleCheck, pluginId);
}

TaskEnqueueResult MultiCameraDetectionModel::reEvaluateSequence()
{
    sequence_->scheduleReEvaluateAll();
    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraDetectionModel::reEvaluateSequence(const std::string& pluginId)
{
    sequence_->scheduleReEvaluate(pluginId);
    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskResult MultiCameraDetectionModel::doReEvaluateAllEntries()
{
    return reevaluator_->reevaluateAll();
}

TaskResult MultiCameraDetectionModel::doReEvaluateAllEntriesSingleCheck(const std::string& pluginId)
{
    return reevaluator_->reevaluateAll(pluginId);
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& MultiCameraDetectionModel::getEntryPluginsFactory() const
{
    return FrameSetPlugins::factories();
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& MultiCameraDetectionModel::getSequencePluginsFactory() const
{
    return FrameSetSequencePlugins::factories();
}

std::shared_ptr<const ParameterOwner> MultiCameraDetectionModel::getSharedParameterOwner() const
{
    return std::static_pointer_cast<const ParameterOwner>(
        std::static_pointer_cast<const MultiCameraDetectionModel>(shared_from_this())
    );
}

//
void MultiCameraDetectionModel::boardFromImages(const MessageTask& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());

    if (camId.has_value())
    {
        const auto status = message.body().status();

        if (status == MessageTaskBody::TaskStatus::SUCCESS)
        {
            if (const auto model = detectors_->get(camId.value()))
            {
                const std::optional<std::shared_ptr<DetectionResult>> last = model->detections().back();
                collector_->fill(camId.value(), last.value_or(nullptr));
            }
        }
        else if (status == MessageTaskBody::TaskStatus::FAIL)
        {
            updateLogs(Log(
                "Model " + camId.value() + " failed to detect board from images in the set " + currentFrameSet_->describe(),
                Log::Level::ERR));

            collector_->fill(camId.value(), nullptr);
        }
    }

    updateLogsMessage(message);
}

void MultiCameraDetectionModel::onBoardFromImages(const MessageTask& message)
{
    worker_.enqueueTask(&MultiCameraDetectionModel::boardFromImages, this, message);
}

//
void MultiCameraDetectionModel::boardFromLive(const MessageTask& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());

    if (camId.has_value())
    {
        updateLogs(Log(
            "Model " + camId.value() + " failed to detect board from images in the set " + currentFrameSet_->describe(),
            Log::Level::ERR));

        collector_->fill(camId.value(), nullptr);   // Otherwise the loop would wait for it forever
    }

    updateLogsMessage(message);
}

void MultiCameraDetectionModel::onBoardFromLive(const MessageTask& message)
{
    // Pending/started/success are not interesting here (and would flood the log at frame rate).
    if (message.body().status() != MessageTaskBody::TaskStatus::FAIL)
        return;

    worker_.enqueueTask(&MultiCameraDetectionModel::boardFromLive, this, message);
}

//
void MultiCameraDetectionModel::storedLiveBoard(const MessageP<std::shared_ptr<DetectionResult>>& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());
    if (!camId.has_value())
        return;

    const std::shared_ptr<DetectionResult>& detection = message.body().getPayload();

    if (!collector_->fillIfEmpty(camId.value(), detection))
        return;

    // Keep it out of the detector's eviction until the frame set is resolved.
    if (const auto model = detectors_->get(camId.value()))
        model->pin(detection->id());
}

void MultiCameraDetectionModel::onStoredLiveBoard(const MessageP<std::shared_ptr<DetectionResult>>& message)
{
    worker_.enqueueTask(&MultiCameraDetectionModel::storedLiveBoard, this, message);
}

//
TaskResult MultiCameraDetectionModel::boardUpdate(const MessageP<DetectionMap::Entry>& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());
    if (!camId.has_value())
        return unknownDetector(message.sourceId());

    return reconciler_->onDetectionUpdated(camId.value(), message.body().getPayload());
}

void MultiCameraDetectionModel::onBoardUpdate(const MessageP<DetectionMap::Entry>& message)
{
    enqueueMessageTask(MSG_FRAME_SET_UPDATE, {}, &MultiCameraDetectionModel::boardUpdate, this, message);
}

//
TaskResult MultiCameraDetectionModel::boardRemoved(const MessageP<DetectionMap::Entry>& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());
    if (!camId.has_value())
        return unknownDetector(message.sourceId());

    return reconciler_->onDetectionRemoved(camId.value(), message.body().getPayload());
}

void MultiCameraDetectionModel::onBoardRemoved(const MessageP<DetectionMap::Entry>& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());

    // Unknown detector: let the handler report it.
    if (camId.has_value() && !cascade_->shouldHandle(camId.value()))
        return;

    enqueueMessageTask(MSG_FRAME_SET_UPDATE, {}, &MultiCameraDetectionModel::boardRemoved, this, message);
}

//
TaskResult MultiCameraDetectionModel::allBoardsRemoved(const Message& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());
    if (!camId.has_value())
        return unknownDetector(message.sourceId());

    return reconciler_->onAllDetectionsRemoved(camId.value());
}

void MultiCameraDetectionModel::onAllBoardsRemoved(const Message& message)
{
    const std::optional<std::string> camId = detectors_->cameraIdOf(message.sourceId());

    if (camId.has_value() && !cascade_->shouldHandle(camId.value()))
        return;

    enqueueMessageTask(MSG_FRAME_SET_UPDATE, {}, &MultiCameraDetectionModel::allBoardsRemoved, this, message);
}

//
void MultiCameraDetectionModel::rigChanged()
{
    const Rig rig = rig_.get();
    const std::vector<std::string> cameraIds = rig.camerasIds();

    if (!detectors_->matches(cameraIds))
    {
        endSession();
        rebuildDetectors(cameraIds);
    }
}

void MultiCameraDetectionModel::onRigChanged(const Message&)
{
    worker_.enqueueTask(&MultiCameraDetectionModel::rigChanged, this);
}
