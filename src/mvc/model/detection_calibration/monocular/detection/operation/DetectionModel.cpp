#include "DetectionModel.hpp"
#include <camera_manager/CameraManager.hpp>
#include <calibration/Board.hpp>
#include "DetectionModelRegistry.hpp"
#include "board/EvaluatedBoard.hpp"
#include "board/BoardPlugins.hpp"
#include "board_sequence/BoardSequencePlugins.hpp"
#include "board_sequence/EvaluatedBoardSequence.hpp"
#include "AutoCapture.hpp"
#include "BoardReprocessor.hpp"
#include "CameraAcquisition.hpp"
#include "DetectionIngestor.hpp"
#include "DetectionParameterSchema.hpp"
#include "DetectionPipeline.hpp"
#include "DetectionRepository.hpp"
#include "DetectionSession.hpp"
#include "ImagePreprocessor.hpp"
#include "LiveDetectionBuffer.hpp"
#include "PatternParametersBuilder.hpp"
#include "SequenceEvaluationService.hpp"


/**
 * The ONLY place where detection events become messages/logs. Being a nested
 * class, it can reach the publisher/logger members inherited by the model.
 */
class DetectionModel::ModelEvents final : public IDetectionEvents
{
public:
    explicit ModelEvents(DetectionModel& model) : model_(model) {}

    void boardStored(const DetectionMap::Entry& e) override
    { model_.publish(MessageBodyP<DetectionMap::Entry>(MSG_BOARD_STORED, e)); }

    void boardUpdated(const DetectionMap::Entry& e) override
    { model_.publish(MessageBodyP<DetectionMap::Entry>(MSG_BOARD_UPDATE, e)); }

    void boardRemoved(const DetectionMap::Entry& e) override
    { model_.publish(MessageBodyP<DetectionMap::Entry>(MSG_BOARD_REMOVED, e)); }

    void allBoardsRemoved() override
    { model_.publish(MessageBody(MSG_ALL_BOARDS_REMOVED)); }

    void liveBoardStored(const std::shared_ptr<DetectionResult>& r) override
    { model_.publish(MessageBodyP<std::shared_ptr<DetectionResult>>(MSG_LIVE_BOARD_STORED, r)); }

    void sequenceReevaluated(const std::shared_ptr<EvaluatedBoardSequence>& s) override
    { model_.publish(MessageBodyP<std::shared_ptr<EvaluatedBoardSequence>>(MSG_BOARD_SEQUENCE_REEVALUATED, s)); }

    void sessionCleared() override
    { model_.publish(MessageBody(MSG_SESSION_CLEARED)); }

    void liveTaskPending() override
    { model_.publish(MessageTaskBody::pending(MSG_BOARD_FROM_LIVE)); }

    void liveTaskStarted() override
    { model_.publish(MessageTaskBody::started(MSG_BOARD_FROM_LIVE)); }

    void liveTaskSucceeded() override
    { model_.publish(MessageTaskBody::success(MSG_BOARD_FROM_LIVE)); }

    void liveTaskRejected(TaskEnqueueResult reason) override
    { model_.publish(MessageTaskBody::rejected(MSG_BOARD_FROM_LIVE, reason.takeLogs())); }

    void snapshotTaskRejected(TaskEnqueueResult reason) override
    { model_.publish(MessageTaskBody::rejected(MSG_BOARD_FROM_SNAP, reason.takeLogs())); }

private:
    DetectionModel& model_;
};


////////////////////////////////////////////////////////////////////////////////


DetectionModel::DetectionModel(
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<Logger>& logger)
    : CalibrationStageModel(
        std::make_shared<Evaluator<std::shared_ptr<Board>>>(),
        std::make_shared<Evaluator<std::vector<std::shared_ptr<Board>>>>(),
        logger),
      rig_(rig),
      boardGeometry_(boardGeometry)
{
    if (!cameraManager)
    {
        throw std::invalid_argument("cameraManager is nullptr");
    }

    init(cameraManager);
}

DetectionModel::~DetectionModel() = default;

////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<DetectionModel> DetectionModel::create(
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<Logger>& logger)
{
    struct Enabler : public DetectionModel
    {
        Enabler(
            const std::shared_ptr<CameraManager>& cameraManager,
            const SharedObject<Rig>& rig,
            const SharedObject<BoardGeometryConfiguration>& boardGeometry,
            const std::shared_ptr<Logger>& logger)
            : DetectionModel(cameraManager, rig, boardGeometry, logger) {}
    };

    return std::make_shared<Enabler>(cameraManager, rig, boardGeometry, logger);
}

////////////////////////////////////////////////////////////////////////////////

void DetectionModel::shutdown()
{
    endSession();
}

TaskEnqueueResult DetectionModel::startFileSession(
    const std::string& cameraId,
    const std::vector<std::string>& filePaths)
{
    if (filePaths.empty())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Images path is empty", Log::Level::ERR } };
    }

    TaskEnqueueResult begin = beginSession(DetectionSessionType::FILE, cameraId, IntrinsicsSource::RIG);
    if (begin.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return begin;
    }

    enqueueMessageTask(
        MSG_BOARD_FROM_IMAGE,
        {},
        &DetectionModel::doFindBoardFromImages,
        this,
        filePaths
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult DetectionModel::startCameraSession(
    const std::string& cameraId,
    bool snap)
{
    if (cameraId.empty())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera id is empty", Log::Level::ERR } };
    }

    TaskEnqueueResult begin = beginSession(DetectionSessionType::CAMERA, cameraId, IntrinsicsSource::RIG);
    if (begin.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return begin;
    }

    session_->setLive(!snap);

    TaskEnqueueResult res = snap ? camera_->takeSnapshot(cameraId) : camera_->startLive(cameraId);

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        session_->abortStart();
    }

    return res;
}

TaskEnqueueResult DetectionModel::startCameraSession(
    const std::string& cameraId,
    const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet)
{
    if (!frameSet)
    {
        return { TaskEnqueueResult::Status::REJECTED, { "frameSet is nullptr", Log::Level::ERR } };
    }

    if (!frameSet->get(cameraId).has_value())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Frame for camera " + cameraId + " not in set", Log::Level::ERR } };
    }

    TaskEnqueueResult begin = beginSession(DetectionSessionType::CAMERA, cameraId, IntrinsicsSource::CALIBRATED_CAMERA);
    if (begin.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return begin;
    }

    session_->setLive(false);

    enqueueMessageTask(
        MSG_BOARD_FROM_LIVE,
        {},
        &DetectionModel::doFindBoardSyncedLive,
        this,
        frameSet
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void DetectionModel::setAutoCapture(bool enabled)
{
    autoCapture_->setEnabled(enabled);
}

bool DetectionModel::getAutoCapture() const
{
    return autoCapture_->enabled();
}

TaskEnqueueResult DetectionModel::stopSession()
{
    return session_->requestStop();
}

void DetectionModel::endSession()
{
    stopSession();
    clearSession();
}

bool DetectionModel::isSessionOn() const
{
    return session_->isOn();
}

bool DetectionModel::isLiveSession() const
{
    return session_->isLive();
}

bool DetectionModel::isStartingSession() const
{
    return session_->isStarting();
}

DetectionModel::SessionType DetectionModel::sessionType() const
{
    return session_->type();
}

std::optional<std::string> DetectionModel::getWorkingCameraId() const
{
    return session_->cameraId();
}

DetectionMap::Info DetectionModel::detections() const
{
    return repository_->info();
}

std::optional<std::shared_ptr<DetectionResult>> DetectionModel::getLiveDetectionResult(DetectionResult::Id id) const
{
    const std::optional<LiveEntry> entry = liveBuffer_->find(id);
    if (!entry.has_value())
        return std::nullopt;

    return entry->detection;
}

std::shared_ptr<DetectionResult> DetectionModel::getLatestLiveDetectionResult() const
{
    return liveBuffer_->latest();
}

std::vector<std::shared_ptr<EvaluatedBoard>> DetectionModel::getDetectedBoards() const
{
    return repository_->detectedBoards();
}

std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> DetectionModel::getAllOriginalImages() const
{
    return repository_->originalImages();
}

std::shared_ptr<EvaluatedBoardSequence> DetectionModel::getEvaluatedSequence()
{
    return sequence_->latest();
}

std::optional<DetectionMap::Id> DetectionModel::removeDetectionResults(DetectionMap::Id toRemoveId)
{
    const std::optional<DetectionMap::Id> outcome = repository_->remove(toRemoveId);
    if (outcome.has_value())
    {
        sequence_->invalidate();
        reEvaluateSequence();
    }

    return outcome;
}

std::optional<DetectionMap::Id> DetectionModel::removeDetectionResults(DetectionResult::Id toRemoveId)
{
    const std::optional<DetectionMap::Id> outcome = repository_->remove(toRemoveId);
    if (outcome.has_value())
    {
        sequence_->invalidate();
        reEvaluateSequence();
    }

    return outcome;
}

void DetectionModel::removeAllDetectionsResults()
{
    repository_->removeAll();

    sequence_->invalidate();
    reEvaluateSequence();
}

std::optional<DetectionMap::Id> DetectionModel::promoteToSnapshot(DetectionResult::Id frameId)
{
    const std::optional<LiveEntry> entry = liveBuffer_->find(frameId);
    if (!entry.has_value())
        return std::nullopt;

    liveBuffer_->unpin(frameId);

    const DetectionMap::Id newId = repository_->insert(entry->detection, entry->image);

    reEvaluateSequence();

    return newId;
}

bool DetectionModel::pin(DetectionResult::Id frameId)
{
    return liveBuffer_->pin(frameId);
}

void DetectionModel::unpin(DetectionResult::Id frameId)
{
    liveBuffer_->unpin(frameId);
}

TaskResult DetectionModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    int value)
{
    TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);

    if (result.isSuccess() && ImagePreprocessor::affectsOutput(paramId))
        rerunAllBoards();

    return result;
}

TaskResult DetectionModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool value)
{
    TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);

    if (result.isSuccess() && ImagePreprocessor::affectsOutput(paramId))
        rerunAllBoards();

    return result;
}

TaskResult DetectionModel::resetParameter(
    const std::string& paramId,
    const std::string& categoryId)
{
    TaskResult result = ParameterOwner::resetParameter(paramId, categoryId);

    if (result.isSuccess() && ImagePreprocessor::affectsOutput(paramId))
        rerunAllBoards();

    return result;
}

TaskResult DetectionModel::resetDirtyParameters()
{
    TaskResult result = ParameterOwner::resetDirtyParameters();

    // TODO: publish(EVT_CAM_PARAM_CHANGED, Message());

    return result;
}

////////////////////////////////////////////////////////////////////////////////

void DetectionModel::init(const std::shared_ptr<CameraManager>& cameraManager)
{
    boardEval_ = std::static_pointer_cast<Evaluator<std::shared_ptr<Board>>>(entryEvaluator());
    boardSeqEval_ = std::static_pointer_cast<Evaluator<std::vector<std::shared_ptr<Board>>>>(sequenceEvaluator());

    const TaskPoster poster = [this](std::function<void()> task) { worker_.enqueueTask(std::move(task)); };

    events_ = std::make_shared<ModelEvents>(*this);
    session_ = std::make_shared<DetectionSession>();
    repository_ = std::make_shared<DetectionRepository>(events_);
    liveBuffer_ = std::make_shared<LiveDetectionBuffer>(events_);
    sequence_ = std::make_shared<SequenceEvaluationService>(boardSeqEval_, repository_, events_);
    autoCapture_ = std::make_shared<AutoCaptureService>(repository_, sequence_);

    preprocessor_ = std::make_shared<ImagePreprocessor>(
        [this] { return ImagePreprocessor::readSettings(*this); },
        getLogger()
    );
    pipelines_ = std::make_shared<DetectionPipelineFactory>(preprocessor_, boardEval_);

    reprocessor_ = std::make_unique<BoardReprocessor>(
        session_, repository_, sequence_, pipelines_, boardEval_, getLogger()
    );

    ingestor_ = std::make_unique<DetectionIngestor>(
        session_, pipelines_, repository_, sequence_, liveBuffer_
    );

    CameraAcquisition::Hooks hooks;
    hooks.submitSnapshot = [this](const std::shared_ptr<const CvImage>& image) { return findBoardFromSnapTask(image); };

    camera_ = std::make_unique<CameraAcquisition>(
        cameraManager, session_, pipelines_, liveBuffer_, autoCapture_, events_, poster, std::move(hooks), getLogger()
    );

    createDomainParameters();
}

void DetectionModel::createDomainParameters()
{
    std::vector<std::shared_ptr<ParameterInfo>> infos = collectDetectionParameterInfos();
    initParameters(infos);
}

std::optional<CameraIntrinsics> DetectionModel::resolveIntrinsics(
    const std::string& cameraId,
    IntrinsicsSource source) const
{
    try
    {
        const Rig rig = rig_.get();

        if (source == IntrinsicsSource::RIG)
        {
            return rig.camerasIntrinsics().at(cameraId);
        }

        const CalibratedCamera& camera = rig.calibratedCameras().at(cameraId).object();
        return CameraIntrinsics(camera.imageSize(), camera.cameraMatrix(), camera.distortionModel());
    }
    catch (const std::exception&)
    {
        return std::nullopt;    // Camera is not part of the rig
    }
}

TaskEnqueueResult DetectionModel::beginSession(
    DetectionSessionType type,
    const std::string& cameraId,
    IntrinsicsSource source)
{
    // 1. Validate everything that can be validated without side effects
    const std::optional<CameraIntrinsics> intrinsics = resolveIntrinsics(cameraId, source);
    if (!intrinsics.has_value())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera " + cameraId + " is not part of the rig", Log::Level::ERR } };
    }

    TaskResultP<std::shared_ptr<PatternParameters>> patternParameters = makeDetectionParameters();
    if (!patternParameters.isSuccess())
    {
        return { TaskEnqueueResult::Status::REJECTED, patternParameters.takeLogs() };
    }

    // 2. Take ownership of the start
    TaskEnqueueResult gate = session_->tryAcquireStart();
    if (gate.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        return gate;
    }

    // 3. A session on a different source/camera replaces the previous one
    if (session_->requiresReset(type, cameraId))
    {
        clearSession();
    }

    // 4. Publish the new configuration
    const std::optional<std::shared_ptr<PatternParameters>> pattern = patternParameters.takePayload();

    session_->activate(
        type, std::make_shared<const DetectionSessionConfig>(
        DetectionSessionConfig{ cameraId, intrinsics.value(), pattern.value() }
    ));

    subscribeToSharedObjects();

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void DetectionModel::clearSession()
{
    unsubscribeFromSharedObjects();

    repository_->clear();
    liveBuffer_->clearAll();
    session_->reset();

    events_->sessionCleared();

    reEvaluateSequence();
}

void DetectionModel::subscribeToSharedObjects()
{
    if (subscribedToSharedObjects_)
        return;

    rig_.subscribe(MSG_OBJECT_CHANGED, &DetectionModel::onRigChanged, this);
    boardGeometry_.subscribe(MSG_OBJECT_CHANGED, &DetectionModel::onBoardGeometryChanged, this);
    subscribedToSharedObjects_ = true;
}

void DetectionModel::unsubscribeFromSharedObjects()
{
    rig_.unsubscribe(MSG_OBJECT_CHANGED, &DetectionModel::onRigChanged, this);
    boardGeometry_.unsubscribe(MSG_OBJECT_CHANGED, &DetectionModel::onBoardGeometryChanged, this);
    subscribedToSharedObjects_ = false;
}

TaskResultP<std::shared_ptr<PatternParameters>> DetectionModel::makeDetectionParameters() const
{
    try
    {
        return PatternParametersBuilder::build(boardGeometry_.get(), *this);
    }
    catch (const std::exception& ex)
    {
        return { std::nullopt, { ex.what(), Log::Level::ERR } };
    }
}

TaskEnqueueResult DetectionModel::findBoardFromSnapTask(const std::shared_ptr<const CvImage>& image)
{
    session_->markStarted();

    if (!image)
    {
        session_->abortStart();
        return { TaskEnqueueResult::Status::REJECTED, { "image is nullptr", Log::Level::ERR } };
    }

    enqueueMessageTask(
        MSG_BOARD_FROM_SNAP,
        {},
        &DetectionModel::doFindBoardFromSnap,
        this,
        image
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskResult DetectionModel::doFindBoardFromImages(const std::vector<std::string>& filePaths)
{
    return ingestor_->ingestFiles(filePaths);
}

TaskResult DetectionModel::doFindBoardFromSnap(const std::shared_ptr<const CvImage>& originalImage)
{
    return ingestor_->ingestSnapshot(originalImage);
}

TaskResult DetectionModel::doFindBoardSyncedLive(const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet)
{
    return ingestor_->ingestSyncedFrame(frameSet);
}

TaskResult DetectionModel::doRerunAllBoards()
{
    return reprocessor_->redetectAll();
}

TaskResult DetectionModel::doReEvaluateAllBoards()
{
    return reprocessor_->reevaluateAll();
}

TaskResult DetectionModel::doReEvaluateAllBoardsSingleCheck(const std::string& pluginId)
{
    return reprocessor_->reevaluateAll(pluginId);
}

template <typename MsgId, typename Task, typename... Args>
TaskEnqueueResult DetectionModel::enqueueReprocessing(
    const MsgId& message,
    Task task,
    Args&&... args)
{
    if (repository_->info().size() == 0)
        return TaskEnqueueResult::Status::ALREADY_DONE;

    if (reprocessor_->isRunning())
    {
        reprocessor_->requestAnotherPass();     // Coalesce: the running loop will do one more pass
    }
    else
    {
        enqueueMessageTask(message, {}, task, this, std::forward<Args>(args)...);
    }

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult DetectionModel::rerunAllBoards()
{
    return enqueueReprocessing(MSG_BOARD_REDETECTION, &DetectionModel::doRerunAllBoards);
}

TaskEnqueueResult DetectionModel::reEvaluateAllEntries()
{
    return enqueueReprocessing(MSG_BOARD_REEVALUATION, &DetectionModel::doReEvaluateAllBoards);
}

TaskEnqueueResult DetectionModel::reEvaluateAllEntries(const std::string& pluginId)
{
    return enqueueReprocessing(MSG_BOARD_REEVALUATION, &DetectionModel::doReEvaluateAllBoardsSingleCheck, pluginId);
}

TaskEnqueueResult DetectionModel::reEvaluateSequence()
{
    worker_.enqueueTask([this] { sequence_->reEvaluateAll(); });
    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult DetectionModel::reEvaluateSequence(const std::string& pluginId)
{
    worker_.enqueueTask([this, pluginId] { sequence_->reEvaluate(pluginId); });
    return TaskEnqueueResult::Status::NO_ERRORS;
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& DetectionModel::getEntryPluginsFactory() const
{
    return BoardPlugins::factories();
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& DetectionModel::getSequencePluginsFactory() const
{
    return BoardSequencePlugins::factories();
}

std::shared_ptr<const ParameterOwner> DetectionModel::getSharedParameterOwner() const
{
    return std::static_pointer_cast<const ParameterOwner>(
        std::static_pointer_cast<const DetectionModel>(shared_from_this())
    );
}

void DetectionModel::rigChanged()
{
    const std::shared_ptr<const DetectionSessionConfig> config = session_->config();
    if (!config)
        return;

    const Rig rig = rig_.get();

    if (!rig.camerasIntrinsics().contains(config->cameraId))
    {
        endSession();   // The camera is gone
        return;
    }

    const CameraIntrinsics& newIntrinsics = rig.camerasIntrinsics().at(config->cameraId);
    if (newIntrinsics == config->intrinsics)
        return;

    session_->updateIntrinsics(newIntrinsics);
    rerunAllBoards();
}

void DetectionModel::onRigChanged(const Message&)
{
    // Always go through the worker: the configuration refresh must not be
    // swallowed when a re-processing pass happens to be running.
    worker_.enqueueTask(&DetectionModel::rigChanged, this);
}

void DetectionModel::boardGeometryChanged()
{
    if (!session_->config())
        return;

    TaskResultP<std::shared_ptr<PatternParameters>> patternParameters = makeDetectionParameters();
    if (!patternParameters.isSuccess())
    {
        updateLogs(patternParameters.takeLogs());
        return;
    }

    const std::optional<std::shared_ptr<PatternParameters>> pattern = patternParameters.takePayload();
    session_->updatePattern(pattern.value());

    rerunAllBoards();
}

void DetectionModel::onBoardGeometryChanged(const Message&)
{
    worker_.enqueueTask(&DetectionModel::boardGeometryChanged, this);
}
