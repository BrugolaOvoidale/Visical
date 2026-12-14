#include "MultiCameraCalibrationModel.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/calibrator/MultiCameraCalibrator.hpp>
#include <calibration/calibrator/MultiCameraCalibrationParametersRegistry.hpp>
#include <shared_object/SharedObject.hpp>
#include "calibrated_frame_set/CalibratedFrameSetPlugins.hpp"
#include "calibrated_rig/CalibratedRigPlugins.hpp"


MultiCameraCalibrationModel::MultiCameraCalibrationModel(
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : CalibrationStageModel(
        std::make_shared<Evaluator<CalibratedFrameSet>>(),
        std::make_shared<Evaluator<CalibratedRigSequence>>(),
        logger),
    rig_(rig)
{
    init();
}

///////////////////////////////////////////////////////////////////////////////

std::shared_ptr<MultiCameraCalibrationModel> MultiCameraCalibrationModel::create(
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
{
    struct Enabler : public MultiCameraCalibrationModel
    {
        Enabler(
            const SharedObject<Rig>& rig,
            const std::shared_ptr<Logger>& logger)
            : MultiCameraCalibrationModel(rig, logger) {}
	};

    return std::make_shared<Enabler>(rig, logger);
}

///////////////////////////////////////////////////////////////////////////////

SharedObject<Rig> MultiCameraCalibrationModel::sharedRig() const
{
    return rig_;
}

bool MultiCameraCalibrationModel::setDataset(const std::vector<std::shared_ptr<DetectionFrameSetResult>>& sets)
{
    // TODO: guard if session on

    {
        std::unique_lock lock(workingDatasetMutex_);

        workingDataset_.clear();

        for (const auto& s : sets)
        {
            if (s->isDetected())
                workingDataset_.insert(s);
        }

        excludedSets_.clear();
    }

    {
        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_.reset();
    }

    publish(MessageBody(MSG_NEW_DATASET));

    return true;
}

bool MultiCameraCalibrationModel::includeSet(
    FrameSetMap::Id id,
    bool include)
{
    if (!workingDataset_.contains(id))
        return false;

    {
        std::unique_lock lock(workingDatasetMutex_);

        if (include)
            excludedSets_.erase(id);
        else
            excludedSets_.insert(id);
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateRig();

    return true;
}

void MultiCameraCalibrationModel::includeAllSets(bool include)
{
    {
        std::unique_lock lock(workingDatasetMutex_);

        if (include)
        {
            excludedSets_.clear();
        }
        else
        {
            std::vector<FrameSetMap::Id> ids = workingDataset_.getAllIds();

            excludedSets_ = {
                std::make_move_iterator(ids.begin()),
                std::make_move_iterator(ids.end())
            };
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateRig();
}

void MultiCameraCalibrationModel::includeProblematic(bool include)
{
    std::optional<MultiCameraCalibrationResult> calibrationResult = getLastCalibrationResult();
    if (!calibrationResult.has_value())
        return;

    const std::vector<EvaluatedCalibratedFrameSetEntry>& evaluatedSets = calibrationResult->evaluatedSets();

    {
        std::unique_lock lock(workingDatasetMutex_);

        for (const auto& e : evaluatedSets)
        {
            if (e.frameSet().status() != EvaluatedCalibratedFrameSet::Status::HAS_ISSUES)
                continue;

            if (include)
                excludedSets_.erase(e.mapId());
            else
                excludedSets_.insert(e.mapId());
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateRig();
}

void MultiCameraCalibrationModel::invertSetInclusion()
{
    std::vector<FrameSetMap::Id> ids = workingDataset_.getAllIds();

    {
        std::unique_lock lock(workingDatasetMutex_);

        for (const auto& id : ids)
        {
            if (excludedSets_.contains(id))
                excludedSets_.erase(id);
            else
                excludedSets_.insert(id);
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateRig();
}

std::unordered_set<FrameSetMap::Id> MultiCameraCalibrationModel::excludedSetsIds() const
{
    std::shared_lock lock(workingDatasetMutex_);
    return excludedSets_;
}

TaskEnqueueResult MultiCameraCalibrationModel::calibrateRig()
{
    // TODO: is this ugly?
    if (countSets() == 0)
    {
        return { TaskEnqueueResult::Status::REJECTED, { "No sets stored", Log::Level::ERR } };
    }

    enqueueMessageTask(
        MSG_CALIBRATE_RIG,
        {},
        &MultiCameraCalibrationModel::calibrateRigTask,
        this
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

std::optional<std::shared_ptr<DetectionFrameSetResult>> MultiCameraCalibrationModel::getSet(FrameSetMap::Id id) const
{
    if (!workingDataset_.contains(id))
		return std::nullopt;

    return workingDataset_.at(id);
}

std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> MultiCameraCalibrationModel::getWorkingDataset() const
{
    return workingDataset_.getAll();
}

std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> MultiCameraCalibrationModel::getUsableDataset() const
{
    std::shared_lock lock(workingDatasetMutex_);

    std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> allMap = workingDataset_.getAll();

    for (const auto& id : excludedSets_) allMap.erase(id);

    return allMap;
}

size_t MultiCameraCalibrationModel::countSets() const
{
    return workingDataset_.size();
}

std::optional<FrameSetMap::Id> MultiCameraCalibrationModel::removeSet(FrameSetMap::Id toRemoveId)
{
    std::optional<FrameSetMap::Id> nextIndex = workingDataset_.remove(toRemoveId);

    return nextIndex;
}

std::optional<MultiCameraCalibrationResult> MultiCameraCalibrationModel::getLastCalibrationResult() const
{
    return lastCalibResult_;
}

///////////////////////////////////////////////////////////////////////////////

void MultiCameraCalibrationModel::init()
{
    entryEval_ = std::static_pointer_cast<Evaluator<CalibratedFrameSet>>(entryEvaluator());

    sequenceEval_ = std::static_pointer_cast<Evaluator<CalibratedRigSequence>>(sequenceEvaluator());

    createDomainParameters();
}

void MultiCameraCalibrationModel::createDomainParameters()
{
    //
    MultiCameraCalibrationParametersRegistry calibParamsRegistry;

    initParameters(calibParamsRegistry.getAllParameters());
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& MultiCameraCalibrationModel::getEntryPluginsFactory() const
{
    return CalibratedFrameSetPlugins::factories();
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& MultiCameraCalibrationModel::getSequencePluginsFactory() const
{
    return CalibratedRigPlugins::factories();
}

std::optional<MultiCameraCalibrationParameters> MultiCameraCalibrationModel::getCalibrationParameters()
{
    try
    {
        MultiCameraCalibrationParameters calibParams;

        calibParams.minCornersForPnP = getParameter("min_corners_for_pnp", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<int>();

        calibParams.minSharedFramesForEdge = getParameter("min_shared_frames_for_edge", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<int>();

        calibParams.maxPnPReprojError = getParameter("max_pnp_reproj_error", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<double>();

        calibParams.huberLossDelta = getParameter("huber_loss_delta", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<double>();

        calibParams.useRansacPnP = getParameter("use_ransac_pnp", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<bool>();

        calibParams.maxSolverIterations = getParameter("max_solver_iterations", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<int>();

        calibParams.solverVerbose = getParameter("solver_verbose", MultiCameraCalibrationParametersRegistry::CATEGORY, true)->getValue<bool>();

        return calibParams;
    }
    catch (const std::exception& ex)
    {
        auto err = ex.what();

        return std::nullopt;
    }
    catch (...)
    {
        return std::nullopt;
    }
}

TaskResultP<MultiCameraCalibrationResult> MultiCameraCalibrationModel::calibrateRigTask()
{
    std::optional<ActivityFlag::Scope> calibrating = calibration_.tryScope();

    while (true)
    {
        TaskResultP<MultiCameraCalibrationResult> result = calibrateRigOnce();

        if (rerunRequested_.exchange(false))
            continue;   // inputs changed: discard this result, run again

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = result.tryGetPayload();

        return result;
    }
}

TaskResultP<MultiCameraCalibrationResult> MultiCameraCalibrationModel::calibrateRigOnce()
{
    const std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> usableSets = getUsableDataset();

    if (usableSets.empty())
    {
        return { std::nullopt, { "No detected boards stored", Log::Level::ERR } };
    }

    std::optional<MultiCameraCalibrationParameters> calibParams = getCalibrationParameters();
    if (!calibParams.has_value())
    {
        return { std::nullopt, { "Could not create calibration parameters", Log::Level::ERR } };
    }

    const Rig rig = rig_.get();
    const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

    std::map<CameraId, CalibratedCamera> rigToCalib;
    std::unordered_map<std::string, CalibratedCamera> usedCameras;
    std::unordered_map<CameraId, std::string> camIdxToCamId;
    std::unordered_map<std::string, CameraId> camIdToCamIdx;

    int idx = 0;
    for (const auto& [camId, evalCam] : calibratedCameras)
    {
        CameraId currStrongCamId(idx);

        rigToCalib.emplace(currStrongCamId, evalCam.object());

        usedCameras.emplace(camId, evalCam.object());

        camIdxToCamId.emplace(currStrongCamId, camId);

        camIdToCamIdx.emplace(camId, currStrongCamId);

        ++idx;
    }

    calibParams->referenceCamera = camIdToCamIdx.at(rig.referenceCameraId()).get();

    MultiCameraCalibrator calibrator(rigToCalib, std::move(calibParams.value()));

    std::map<CameraId, std::map<FrameSetId, Board>> boards;
    std::unordered_map<FrameSetMap::Id, FrameSetId> workingDatasetIds;
    workingDatasetIds.reserve(usableSets.size());

    for (const auto& [mapId, frameSetRes] : usableSets)
    {
        workingDatasetIds.emplace(mapId, frameSetRes->frameSetMetadata()->id());

        const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = frameSetRes->frameSet();

        for (const auto& [camId, detRes] : frameSet)
        {
            boards[camIdToCamIdx.at(camId)].insert_or_assign(
                frameSetRes->frameSetMetadata()->id(),
                *detRes->evaluatedBoard()->object()
            );
        }
    }

    std::optional<CalibratedRig> calibratedRig;
    try
    {
        calibratedRig = calibrator.calibrate(boards);
    }
    catch (const std::exception& ex)
    {
        return { std::nullopt, { ex.what(), Log::Level::ERR } };
    }

    const std::map<FrameSetId, CalibratedFrameSet>& calibFrameSets = calibratedRig->frameSets();
    std::vector<EvaluatedCalibratedFrameSetEntry> evalCalibFrameSets;
    evalCalibFrameSets.reserve(calibFrameSets.size());
    for (const auto& [mapId, framSetId] : workingDatasetIds)
    {
        evalCalibFrameSets.emplace_back(
            mapId,
            entryEval_->evaluate(calibFrameSets.at(framSetId))
        );
    }

    EvaluationResult<CalibratedRigSequence> evalSeqRes = sequenceEval_->evaluate(CalibratedRigSequence(
        std::move(calibratedRig.value()),
        std::move(usedCameras),
        std::move(camIdxToCamId)
    ));


    std::unique_lock lock(lastCalibResultMutex_);

    lastCalibResult_ = MultiCameraCalibrationResult(
        EvaluatedCalibratedRig(std::move(evalSeqRes.object().rig), evalSeqRes.assessments()),
        std::move(evalCalibFrameSets),
        std::move(evalSeqRes.object().calibratedCameras),
        std::move(evalSeqRes.object().cameras)
    );

    return lastCalibResult_;
}

TaskEnqueueResult MultiCameraCalibrationModel::reEvaluateAllEntries()
{
    if (workingDataset_.empty())
        return TaskEnqueueResult::Status::ALREADY_DONE;

    worker_.enqueueTask(
        &MultiCameraCalibrationModel::doReEvaluateAllEntries,
        this
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraCalibrationModel::reEvaluateAllEntries(const std::string& pluginId)
{
    if (workingDataset_.empty())
        return TaskEnqueueResult::Status::ALREADY_DONE;

    worker_.enqueueTask(
        &MultiCameraCalibrationModel::doReEvaluateAllEntriesSingleCheck,
        this,
        pluginId
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraCalibrationModel::reEvaluateSequence()
{
    worker_.enqueueTask(&MultiCameraCalibrationModel::doReEvaluateSequence, this);

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult MultiCameraCalibrationModel::reEvaluateSequence(const std::string& pluginId)
{
    worker_.enqueueTask(&MultiCameraCalibrationModel::doReEvaluateSequenceSingleCheck, this, pluginId);

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void MultiCameraCalibrationModel::doReEvaluateAllEntries()
{
    std::vector<EvaluatedCalibratedFrameSetEntry> newEvalFrameSets;

    std::optional<MultiCameraCalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        const std::vector<EvaluatedCalibratedFrameSetEntry>& oldEvalFrameSets = lastCalibRes->evaluatedSets();

        newEvalFrameSets.reserve(oldEvalFrameSets.size());

        for (const auto& entry : oldEvalFrameSets)
        {
            newEvalFrameSets.emplace_back(
                entry.mapId(),
                entryEval_->evaluate(entry.frameSet().object())
            );
        }

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = MultiCameraCalibrationResult(
            lastCalibRes->rig(),
            newEvalFrameSets,
            lastCalibRes->usedCameras(),
            lastCalibRes->cameraIdToString()
        );
    }

    publish(MessageBodyP<std::vector<EvaluatedCalibratedFrameSetEntry>>(MSG_CALIB_FRAME_SET_REEVALUATION, std::move(newEvalFrameSets)));
}

void MultiCameraCalibrationModel::doReEvaluateAllEntriesSingleCheck(const std::string& pluginId)
{
    std::vector<EvaluatedCalibratedFrameSetEntry> newEvalFrameSets;

    std::optional<MultiCameraCalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        const std::vector<EvaluatedCalibratedFrameSetEntry>& oldEvalFrameSets = lastCalibRes->evaluatedSets();

        newEvalFrameSets.reserve(oldEvalFrameSets.size());

        for (const auto& entry : oldEvalFrameSets)
        {
            newEvalFrameSets.emplace_back(
                entry.mapId(),
                entryEval_->updateEvaluation(entry.frameSet().object(), pluginId)
            );
        }

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = MultiCameraCalibrationResult(
            lastCalibRes->rig(),
            newEvalFrameSets,
            lastCalibRes->usedCameras(),
            lastCalibRes->cameraIdToString()
        );
    }

    publish(MessageBodyP<std::vector<EvaluatedCalibratedFrameSetEntry>>(MSG_CALIB_FRAME_SET_REEVALUATION, std::move(newEvalFrameSets)));
}

void MultiCameraCalibrationModel::doReEvaluateSequence()
{
    std::optional<EvaluatedCalibratedRig> newEval;

    std::optional<MultiCameraCalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        EvaluationResult<CalibratedRigSequence> evalSeqRes = sequenceEval_->evaluate(CalibratedRigSequence(
            std::move(lastCalibRes->rig().object()),
            std::move(lastCalibRes->usedCameras()),
            std::move(lastCalibRes->cameraIdToString())
        ));

        newEval = EvaluatedCalibratedRig(std::move(evalSeqRes.object().rig), evalSeqRes.assessments());

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = MultiCameraCalibrationResult(
            newEval.value(),
            lastCalibRes->evaluatedSets(),
            lastCalibRes->usedCameras(),
            lastCalibRes->cameraIdToString()
        );
    }

    if (newEval.has_value())
    {
        publish(MessageBodyP<EvaluatedCalibratedRig>(MSG_CALIB_RIG_REEVALUATION, std::move(newEval.value())));
    }
}

void MultiCameraCalibrationModel::doReEvaluateSequenceSingleCheck(const std::string& pluginId)
{
    std::optional<EvaluatedCalibratedRig> newEval;

    std::optional<MultiCameraCalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        EvaluationResult<CalibratedRigSequence> oldEval(
            CalibratedRigSequence(
                lastCalibRes->rig().object(),
                lastCalibRes->usedCameras(),
                lastCalibRes->cameraIdToString()
            ),
            lastCalibRes->rig().assessments()
        );

        EvaluationResult<CalibratedRigSequence> evalSeqRes = sequenceEval_->updateEvaluation(oldEval, pluginId);

        newEval = EvaluatedCalibratedRig(std::move(evalSeqRes.object().rig), evalSeqRes.assessments());


        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = MultiCameraCalibrationResult(
            newEval.value(),
            lastCalibRes->evaluatedSets(),
            lastCalibRes->usedCameras(),
            lastCalibRes->cameraIdToString()
        );
    }

    if (newEval.has_value())
    {
        publish(MessageBodyP<EvaluatedCalibratedRig>(MSG_CALIB_RIG_REEVALUATION, std::move(newEval.value())));
    }
}

std::shared_ptr<const ParameterOwner> MultiCameraCalibrationModel::getSharedParameterOwner() const
{
    return std::static_pointer_cast<const ParameterOwner>(
        std::static_pointer_cast<const MultiCameraCalibrationModel>(shared_from_this())
    );
}
