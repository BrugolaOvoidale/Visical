#include "CalibrationModel.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/Board.hpp>
#include <calibration/calibrator/Calibrator.hpp>
#include <calibration/calibrator/CalibrationParametersRegistry.hpp>
#include <shared_object/SharedObject.hpp>
#include <opencv2/calib3d.hpp>
#include "calibrated_board/CalibratedBoardPlugins.hpp"
#include "camera_model/CameraModelPlugins.hpp"


CalibrationModel::CalibrationModel(
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : CalibrationStageModel(
        std::make_shared<Evaluator<CalibratedBoard>>(),
        std::make_shared<Evaluator<CalibratedCamera>>(),
        logger),
    rig_(rig)
{
    init();
}

///////////////////////////////////////////////////////////////////////////////

std::shared_ptr<CalibrationModel> CalibrationModel::create(
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
{
    struct Enabler : public CalibrationModel
    {
        Enabler(
            const SharedObject<Rig>& rig,
            const std::shared_ptr<Logger>& logger)
            : CalibrationModel(rig, logger) {}
	};

    return std::make_shared<Enabler>(rig, logger);
}

///////////////////////////////////////////////////////////////////////////////

bool CalibrationModel::setDataset(
    const std::vector<std::shared_ptr<Board>>& boards,
    const std::string& tag)
{
    // TODO: guard if session on

    {
        std::unique_lock lock(workingDatasetMutex_);

        workingDataset_.clear();

        for (const auto& board : boards)
        {
            if (board->isDetected())
                workingDataset_.insert(board);
        }

        workingDatasetTag_ = tag;

        excludedBoards_.clear();
    }

    {
        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_.reset();
    }

    validateCalibrationParameters();

    publish(MessageBody(MSG_NEW_DATASET));

    return true;
}

bool CalibrationModel::includeBoard(
    BoardMap::Id id,
    bool include)
{
    std::shared_lock lock(workingDatasetMutex_);
    if (!workingDataset_.contains(id))
        return false;

    if (include)
        excludedBoards_.erase(id);
    else
        excludedBoards_.insert(id);

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateCamera();

    return true;
}

void CalibrationModel::includeAllBoards(bool include)
{
    {
        std::unique_lock lock(workingDatasetMutex_);

        if (include)
        {
            excludedBoards_.clear();
        }
        else
        {
            std::vector<BoardMap::Id> ids = workingDataset_.getAllIds();

            excludedBoards_ = {
                std::make_move_iterator(ids.begin()),
                std::make_move_iterator(ids.end())
            };
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateCamera();
}

void CalibrationModel::includeProblematic(bool include)
{
    std::optional<CalibrationResult> calibrationResult = getLastCalibrationResult();
    if (!calibrationResult.has_value())
        return;

    const std::vector<EvaluatedCalibratedBoardEntry>& evaluatedBoards = calibrationResult->evaluatedBoards();

    {
        std::unique_lock lock(workingDatasetMutex_);

        for (const auto& e : evaluatedBoards)
        {
            if (e.evaluatedCalibratedBoard().status() != EvaluatedCalibratedBoard::Status::HAS_ISSUES)
                continue;

            if (include)
                excludedBoards_.erase(e.mapId());
            else
                excludedBoards_.insert(e.mapId());
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateCamera();
}

void CalibrationModel::invertBoardInclusion()
{
    std::vector<BoardMap::Id> ids = workingDataset_.getAllIds();

    {
        std::unique_lock lock(workingDatasetMutex_);

        for (const auto& id : ids)
        {
            if (excludedBoards_.contains(id))
                excludedBoards_.erase(id);
            else
                excludedBoards_.insert(id);
        }
    }

    if (calibration_.active())
        rerunRequested_.store(true);
    else
        calibrateCamera();
}

bool CalibrationModel::excludeBoard(BoardMap::Id id)
{
    return includeBoard(id, false);
}

std::unordered_set<BoardMap::Id> CalibrationModel::excludedBoardsIds() const
{
    std::shared_lock lock(workingDatasetMutex_);
    return excludedBoards_;
}

TaskEnqueueResult CalibrationModel::calibrateCamera()
{
    // TODO: is this ugly?
    if (countBoards() == 0)
    {
        return { TaskEnqueueResult::Status::REJECTED, { "No boards stored", Log::Level::ERR } };
    }

    enqueueMessageTask(
        MSG_CALIBRATE_CAMERA,
        {},
        &CalibrationModel::calibrateCameraTask,
        this
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskResultP<CvImage> CalibrationModel::undistort(const CvImage& image) const
{
    std::optional<CalibrationResult> opt_calibRes = getLastCalibrationResult();
    if (!opt_calibRes.has_value())
        return { std::nullopt, "No calibration results are available" };

    const CalibrationResult& calibRes = opt_calibRes.value();

    const cv::Mat optimalCamMatrix = cv::getOptimalNewCameraMatrix(
        calibRes.evaluatedCalibratedCamera().object().cameraMatrix(),
        calibRes.evaluatedCalibratedCamera().object().distortionModel().coeffs(),
        image.size(),
        1
    );

    cv::Mat undistortedMat;

    cv::undistort(
        image.mat(),
        undistortedMat,
        optimalCamMatrix,
        calibRes.evaluatedCalibratedCamera().object().distortionModel().coeffs()
    );

    return CvImage(undistortedMat);
}

std::optional<std::shared_ptr<Board>> CalibrationModel::getBoard(BoardMap::Id id) const
{
    std::shared_lock lock(workingDatasetMutex_);

    if (!workingDataset_.contains(id))
		return std::nullopt;

    return workingDataset_.at(id);
}

std::map<BoardMap::Id, std::shared_ptr<Board>> CalibrationModel::getWorkingDataset() const
{
    std::shared_lock lock(workingDatasetMutex_);
    return workingDataset_.getAll();
}

std::map<BoardMap::Id, std::shared_ptr<Board>> CalibrationModel::getUsableDataset() const
{
    std::shared_lock lock(workingDatasetMutex_);

    std::map<BoardMap::Id, std::shared_ptr<Board>> allMap = workingDataset_.getAll();

    for (const auto& id : excludedBoards_) allMap.erase(id);

    return allMap;
}

std::string CalibrationModel::getWorkingDatasetTag() const
{
    std::shared_lock lock(workingDatasetMutex_);
    return workingDatasetTag_;
}

size_t CalibrationModel::countBoards() const
{
    std::shared_lock lock(workingDatasetMutex_);
    return workingDataset_.size();
}

std::optional<BoardMap::Id> CalibrationModel::removeBoard(BoardMap::Id toRemoveId)
{
    std::optional<BoardMap::Id> nextIndex = std::nullopt;
    {
        std::unique_lock lock(workingDatasetMutex_);
        nextIndex = workingDataset_.remove(toRemoveId);
    }

    return nextIndex;
}

std::optional<CalibrationResult> CalibrationModel::getLastCalibrationResult() const
{
    return lastCalibResult_;
}

///////////////////////////////////////////////////////////////////////////////

void CalibrationModel::init()
{
    boardEval_ = std::static_pointer_cast<Evaluator<CalibratedBoard>>(entryEvaluator());

    boardSeqEval_ = std::static_pointer_cast<Evaluator<CalibratedCamera>>(sequenceEvaluator());

    createDomainParameters();

    rig_.subscribe(MSG_OBJECT_CHANGED, &CalibrationModel::onCamIntrinsicsChanged, this);

    validateCalibrationParameters();
}

void CalibrationModel::createDomainParameters()
{
    //
    CalibrationParametersRegistry calibParamsRegistry;

    initParameters(calibParamsRegistry.getAllParameters());
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& CalibrationModel::getEntryPluginsFactory() const
{
    return CalibratedBoardPlugins::factories();
}

const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& CalibrationModel::getSequencePluginsFactory() const
{
    return CameraModelPlugins::factories();
}

void CalibrationModel::validateCalibrationParameters()
{
    const Rig rig = rig_.get();
    const std::unordered_map<std::string, CameraIntrinsics>& cameraIntrinsics = rig.camerasIntrinsics();

    CameraIntrinsics::Mode mode;

    if (cameraIntrinsics.contains(getWorkingDatasetTag()))
        mode = cameraIntrinsics.at(getWorkingDatasetTag()).mode();
    else
        mode = CameraIntrinsics::Mode::FREE;

    switch (mode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
        {
            getCurrentWritableParam("principal_point_mode", CalibrationParametersRegistry::CATEGORY)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix principal point when camera intrinsics are automatic"
            );

            getCurrentWritableParam("focal_length_mode", CalibrationParametersRegistry::CATEGORY)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix focal length when camera intrinsics are automatic"
            );

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix tangential distortion when camera intrinsics are automatic"
            );

            std::shared_ptr<Parameter> initialGuess = getCurrentWritableParam("use_initial_guess", CalibrationParametersRegistry::CATEGORY);
            initialGuess->resetImposedAccessMode();
            initialGuess->setValue<bool>(false);
            initialGuess->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot make an initial guess when camera intrinsics are automatic"
            );

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix tangential distortion when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k1", CalibrationParametersRegistry::CATEGORY_STANDARD)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k1 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k2", CalibrationParametersRegistry::CATEGORY_STANDARD)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k2 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k3", CalibrationParametersRegistry::CATEGORY_STANDARD)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k3 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k4", CalibrationParametersRegistry::CATEGORY_RATIONAL)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k4 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k5", CalibrationParametersRegistry::CATEGORY_RATIONAL)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k5 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_k6", CalibrationParametersRegistry::CATEGORY_RATIONAL)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix k6 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_s1s2s3s4", CalibrationParametersRegistry::CATEGORY_THIN_PRISM)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix s1s2s3s4 when camera intrinsics are automatic"
            );

            getCurrentWritableParam("fix_tauxtauy", CalibrationParametersRegistry::CATEGORY_TILTED)->setImposedAccessMode(
                AccessMode::READONLY,
                "Cannot fix tauX and tauY when camera intrinsics are automatic"
            );

            break;
        }

        case CameraIntrinsics::Mode::FROM_HARDWARE:
        {
            getCurrentWritableParam("principal_point_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("focal_length_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            std::shared_ptr<Parameter> initialGuess = getCurrentWritableParam("use_initial_guess", CalibrationParametersRegistry::CATEGORY);
            initialGuess->resetImposedAccessMode();
            initialGuess->setValue<bool>(true);
            initialGuess->setImposedAccessMode(
                AccessMode::READONLY,
                "Initial guess is required when camera intrinsics are from hardware"
            );

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k1", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k2", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k3", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k4", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k5", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k6", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_s1s2s3s4", CalibrationParametersRegistry::CATEGORY_THIN_PRISM)->resetImposedAccessMode();

            getCurrentWritableParam("fix_tauxtauy", CalibrationParametersRegistry::CATEGORY_TILTED)->resetImposedAccessMode();

            break;
        }

        case CameraIntrinsics::Mode::FREE:
        {
            getCurrentWritableParam("principal_point_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("focal_length_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            std::shared_ptr<Parameter> initialGuess = getCurrentWritableParam("use_initial_guess", CalibrationParametersRegistry::CATEGORY);
            initialGuess->resetImposedAccessMode();
            initialGuess->setValue<bool>(
                getDefaultParameter("use_initial_guess", CalibrationParametersRegistry::CATEGORY)->getValue<bool>()
            );

            getCurrentWritableParam("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k1", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k2", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k3", CalibrationParametersRegistry::CATEGORY_STANDARD)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k4", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k5", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_k6", CalibrationParametersRegistry::CATEGORY_RATIONAL)->resetImposedAccessMode();

            getCurrentWritableParam("fix_s1s2s3s4", CalibrationParametersRegistry::CATEGORY_THIN_PRISM)->resetImposedAccessMode();

            getCurrentWritableParam("fix_tauxtauy", CalibrationParametersRegistry::CATEGORY_TILTED)->resetImposedAccessMode();

            break;
        }
    }

    publish(MessageBody(MSG_CALIBRATION_PARAMETERS_CHANGED));
}

std::optional<CalibrationParameters> CalibrationModel::getCalibrationParameters()
{
    try
    {
        CalibrationParameters calibParams;

        calibParams.solver = UtilityFunctions::enumFromString<CalibrationParameters::SolverType>(getParameter("solver_type", CalibrationParametersRegistry::CATEGORY, true)->getValue<std::string>()
        ).value();

        calibParams.ppMode = UtilityFunctions::enumFromString<CalibrationParameters::PrincipalPointMode>(getParameter("principal_point_mode", CalibrationParametersRegistry::CATEGORY, true)->getValue<std::string>()
        ).value();

        calibParams.focalMode = UtilityFunctions::enumFromString<CalibrationParameters::FocalLengthMode>(getParameter("focal_length_mode", CalibrationParametersRegistry::CATEGORY, true)->getValue<std::string>()
        ).value();

        calibParams.tangentialMode = UtilityFunctions::enumFromString<CalibrationParameters::TangentialDistortionMode>(getParameter("tangential_distortion_mode", CalibrationParametersRegistry::CATEGORY, true)->getValue<std::string>()
        ).value();

        calibParams.useInitialGuess = getParameter("use_initial_guess", CalibrationParametersRegistry::CATEGORY, true)->getValue<bool>();
       
        calibParams.fixK1 = getParameter("fix_k1", CalibrationParametersRegistry::CATEGORY_STANDARD, true)->getValue<bool>();
        
        calibParams.fixK2 = getParameter("fix_k2", CalibrationParametersRegistry::CATEGORY_STANDARD, true)->getValue<bool>();
        
        calibParams.fixK3 = getParameter("fix_k3", CalibrationParametersRegistry::CATEGORY_STANDARD, true)->getValue<bool>();

        calibParams.fixK4 = getParameter("fix_k4", CalibrationParametersRegistry::CATEGORY_RATIONAL, true)->getValue<bool>();

        calibParams.fixK5 = getParameter("fix_k5", CalibrationParametersRegistry::CATEGORY_RATIONAL, true)->getValue<bool>();

        calibParams.fixK6 = getParameter("fix_k6", CalibrationParametersRegistry::CATEGORY_RATIONAL, true)->getValue<bool>();

        calibParams.fixS1S2S3S4 = getParameter("fix_s1s2s3s4", CalibrationParametersRegistry::CATEGORY_THIN_PRISM, true)->getValue<bool>();

        calibParams.fixTauXTauY = getParameter("fix_tauxtauy", CalibrationParametersRegistry::CATEGORY_TILTED, true)->getValue<bool>();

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

TaskResultP<CalibrationResult> CalibrationModel::calibrateCameraTask()
{
    std::optional<ActivityFlag::Scope> calibrating = calibration_.tryScope();

    while (true)
    {
        TaskResultP<CalibrationResult> result = calibrateCameraOnce();

        if (rerunRequested_.exchange(false))
            continue;   // inputs changed: discard this result, run again

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = result.tryGetPayload();

        return result;
    }
}

TaskResultP<CalibrationResult> CalibrationModel::calibrateCameraOnce()
{
    std::map<BoardMap::Id, std::shared_ptr<Board>> usableBoards = getUsableDataset();
    const std::string workingTag = getWorkingDatasetTag();

    if (usableBoards.empty())
    {
        return { std::nullopt, { "No usable boards stored", Log::Level::ERR } };
    }

    CameraIntrinsics camIntrinsics = rig_.get().camerasIntrinsics().at(workingTag);

    std::optional<CalibrationParameters> calibParams = getCalibrationParameters();
    if (!calibParams.has_value())
    {
        return { std::nullopt, { "Could not create calibration parameters", Log::Level::ERR } };
    }

    Calibrator calibrator(camIntrinsics);
    calibrator.setCalibrationParameters(calibParams.value());

    std::vector<Board> workingDataset;
    workingDataset.reserve(usableBoards.size());
    std::vector<BoardMap::Id> workingDatasetIds;
    workingDatasetIds.reserve(usableBoards.size());
    for (const auto& entry : usableBoards)
    {
		workingDatasetIds.push_back(entry.first);
        workingDataset.push_back(*entry.second);
    }

    std::optional<CalibratedCamera> calibratedCamera;
    try
    {
        calibratedCamera = calibrator.calibrate(workingDataset);
    }
    catch (const std::exception& ex)
    {
        return { std::nullopt, { ex.what(), Log::Level::ERR } };
    }

    const std::vector<CalibratedBoard>& calibBoards = calibratedCamera->calibratedBoards();
    std::vector<EvaluatedCalibratedBoardEntry> evalCalibBoards;
    evalCalibBoards.reserve(calibBoards.size());
    for (size_t i = 0 ; i < usableBoards.size() ; ++i)
    {
        evalCalibBoards.emplace_back(
            workingDatasetIds[i],
            boardEval_->evaluate(calibBoards[i])
        );
    }

    return CalibrationResult(
        workingTag,
        boardSeqEval_->evaluate(calibratedCamera.value()),
        std::move(evalCalibBoards),
        std::move(camIntrinsics)
    );
}

TaskEnqueueResult CalibrationModel::reEvaluateAllEntries()
{
    if (countBoards() == 0)
        return TaskEnqueueResult::Status::ALREADY_DONE;

    worker_.enqueueTask(
        &CalibrationModel::doReEvaluateAllBoards,
        this
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult CalibrationModel::reEvaluateAllEntries(const std::string& pluginId)
{
    if (countBoards() == 0)
        return TaskEnqueueResult::Status::ALREADY_DONE;

    worker_.enqueueTask(
        &CalibrationModel::doReEvaluateAllBoardsSingleCheck,
        this,
        pluginId
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult CalibrationModel::reEvaluateSequence()
{
    worker_.enqueueTask(&CalibrationModel::doReEvaluateSequence, this);

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult CalibrationModel::reEvaluateSequence(const std::string& pluginId)
{
    worker_.enqueueTask(&CalibrationModel::doReEvaluateSequenceSingleCheck, this, pluginId);

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void CalibrationModel::doReEvaluateAllBoards()
{
    std::vector<EvaluatedCalibratedBoardEntry> newEvalCalibBoards;

    std::optional<CalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        const std::vector<EvaluatedCalibratedBoardEntry>& oldEvalCalibBoards = lastCalibRes->evaluatedBoards();

        newEvalCalibBoards.reserve(oldEvalCalibBoards.size());

        for (const auto& entry : oldEvalCalibBoards)
        {
            newEvalCalibBoards.emplace_back(
                entry.mapId(),
                boardEval_->evaluate(entry.evaluatedCalibratedBoard().object())
            );
        }

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = CalibrationResult(
            lastCalibRes->cameraId(),
            lastCalibRes->evaluatedCalibratedCamera(),
            newEvalCalibBoards,
            lastCalibRes->usedCameraIntrinsics()
        );
    }

    publish(MessageBodyP<std::vector<EvaluatedCalibratedBoardEntry>>(MSG_CALIB_BOARD_REEVALUATION, std::move(newEvalCalibBoards)));
}

void CalibrationModel::doReEvaluateAllBoardsSingleCheck(const std::string& pluginId)
{
    std::vector<EvaluatedCalibratedBoardEntry> newEvalCalibBoards;

    std::optional<CalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        const std::vector<EvaluatedCalibratedBoardEntry>& oldEvalCalibBoards = lastCalibRes->evaluatedBoards();

        newEvalCalibBoards.reserve(oldEvalCalibBoards.size());

        for (const auto& entry : oldEvalCalibBoards)
        {
            newEvalCalibBoards.emplace_back(
                entry.mapId(),
                boardEval_->updateEvaluation(entry.evaluatedCalibratedBoard(), pluginId)
            );
        }

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = CalibrationResult(
            lastCalibRes->cameraId(),
            lastCalibRes->evaluatedCalibratedCamera(),
            newEvalCalibBoards,
            lastCalibRes->usedCameraIntrinsics()
        );
    }

    publish(MessageBodyP<std::vector<EvaluatedCalibratedBoardEntry>>(MSG_CALIB_BOARD_REEVALUATION, std::move(newEvalCalibBoards)));
}

void CalibrationModel::doReEvaluateSequence()
{
    std::optional<EvaluatedCalibratedCamera> newEval;

    std::optional<CalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        newEval = boardSeqEval_->evaluate(lastCalibRes->evaluatedCalibratedCamera().object());

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = CalibrationResult(
            lastCalibRes->cameraId(),
            newEval.value(),
            lastCalibRes->evaluatedBoards(),
            lastCalibRes->usedCameraIntrinsics()
        );
    }

    if (newEval.has_value())
    {
        publish(MessageBodyP<EvaluatedCalibratedCamera>(MSG_CAM_MODEL_REEVALUATION, std::move(newEval.value())));
    }
}

void CalibrationModel::doReEvaluateSequenceSingleCheck(const std::string& pluginId)
{
    std::optional<EvaluatedCalibratedCamera> newEval;

    std::optional<CalibrationResult> lastCalibRes = getLastCalibrationResult();
    if (lastCalibRes.has_value())
    {
        newEval = boardSeqEval_->updateEvaluation(lastCalibRes->evaluatedCalibratedCamera(), pluginId);

        std::unique_lock lock(lastCalibResultMutex_);
        lastCalibResult_ = CalibrationResult(
            lastCalibRes->cameraId(),
            newEval.value(),
            lastCalibRes->evaluatedBoards(),
            lastCalibRes->usedCameraIntrinsics()
        );
    }

    if (newEval.has_value())
    {
        publish(MessageBodyP<EvaluatedCalibratedCamera>(MSG_CAM_MODEL_REEVALUATION, std::move(newEval.value())));
    }
}

std::shared_ptr<const ParameterOwner> CalibrationModel::getSharedParameterOwner() const
{
    return std::static_pointer_cast<const ParameterOwner>(
        std::static_pointer_cast<const CalibrationModel>(shared_from_this())
    );
}

void CalibrationModel::onCamIntrinsicsChanged(const Message& msg)
{
    validateCalibrationParameters();
}