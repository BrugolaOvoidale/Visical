#include "CalibrationController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/CalibrationPage.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/setup/CalibrationSetup.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationOperation.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModel.hpp>
#include <mvc/controller/ControllerLogger.hpp>
#include "setup/CalibrationSetupController.hpp"
#include "operation/CalibrationOperationController.hpp"


CalibrationController::CalibrationController(
    CalibrationPage* view,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger),
    rig_(rig)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    view_ = view;

    init(rig);
}

CalibrationController::~CalibrationController() = default;

/////////////////////////////////////////////////////

bool CalibrationController::setDataset(
    const std::vector<std::shared_ptr<EvaluatedBoard>>& evaluatedBoards,
    const std::string& tag)
{
    if (model_->countBoards() != 0)
    {
        const bool answer = view_->AskYesNo(
            "Providing a new working dataset will remove all the currently loaded boards. "
            "Do you want to proceed ? "
        );

        if (!answer)
			return false;
    }

    size_t detectedBoards = 0;
    size_t badBoards = 0;

    for (const auto& e : evaluatedBoards)
    {
        if (!e->object()->isDetected())
            continue;

        ++detectedBoards;

        if (e->status() == EvaluatedBoard::Status::HAS_ISSUES)
            ++badBoards;
    }

    bool onlyGood = false;
    if (badBoards > 0)
    {
        onlyGood = view_->AskYesNo(
            wxString::Format(
                "%zu of %zu detected boards have quality issues.\n"
                "Keep only the %zu good ones?\n"
                "(No = keep all detected boards)",
                badBoards, detectedBoards, detectedBoards - badBoards)
        );
    }

    std::vector<std::shared_ptr<Board>> boards;
    for (const auto& e : evaluatedBoards)
    {
        if (!e->object()->isDetected())
            continue;

        if (onlyGood)
        {
            if (e->status() != EvaluatedBoard::Status::HAS_ISSUES)
                boards.push_back(e->object());
        }
        else
        {
            boards.push_back(e->object());
        }
    }

    const bool isAutoCalibrateOn = view_->GetCalibrationSetup()->IsAutoCalibrateOnNewDatasetChecked();

    operationController_->setDataset(
        boards,
        tag,
        isAutoCalibrateOn
    );

    if (isAutoCalibrateOn)
        view_->GoToPage(view_->GetCalibrationOperation());
    else
        view_->GoToPage(view_->GetCalibrationSetup());

    return true;
}

/////////////////////////////////////////////////////

void CalibrationController::init(const SharedObject<Rig>& rig)
{
    rig.subscribe(MSG_OBJECT_CHANGED, &CalibrationController::onRigChanged, this);

    model_ = CalibrationModel::create(
        rig,
        std::static_pointer_cast<MessageLogger>(getLogger())
    );

    setupController_ = std::make_unique<CalibrationSetupController>(
        view_->GetCalibrationSetup(),
        rig,
        model_,
        getLogger()
    );

    operationController_ = std::make_unique<CalibrationOperationController>(
        view_->GetCalibrationOperation(),
        model_,
        getLogger()
    );

    LoadSettings();

    // View Events
    view_->Bind(GUI_LOAD_SETTINGS, &CalibrationController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &CalibrationController::OnSaveSettings, this);


    // Model messages
    model_->subscribe(MSG_CALIBRATE_CAMERA, &CalibrationController::onCameraCalibration, this)
        .filterBy([](const MessageTaskP<CalibrationResult>& msg)
            {
                return msg.body().status() == MessageTaskBody::TaskStatus::SUCCESS;
            });
    model_->subscribe(MSG_CAM_MODEL_REEVALUATION, &CalibrationController::onCameraReevaluation, this);
}

void CalibrationController::shutdownImpl()
{
    rig_.unsubscribe(MSG_OBJECT_CHANGED, &CalibrationController::onRigChanged, this);

    model_->unsubscribe(MSG_CALIBRATE_CAMERA, &CalibrationController::onCameraCalibration, this);
    model_->unsubscribe(MSG_CAM_MODEL_REEVALUATION, &CalibrationController::onCameraReevaluation, this);

    setupController_->shutdown();

    operationController_->shutdown();
}

//
void CalibrationController::LoadSettings()
{
    operationController_->loadSettings();
}

void CalibrationController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void CalibrationController::SaveSettings()
{
    operationController_->saveSettings();
}

void CalibrationController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void CalibrationController::cameraCalibration(const MessageTaskP<CalibrationResult>& message)
{
    const Rig oldRig = rig_.get();
    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibCams = oldRig.calibratedCameras();
    const CalibrationResult& calibRes = message.body().getPayload();
    const std::string& evalCamId = calibRes.cameraId();
    const EvaluatedCalibratedCamera& evalCam = calibRes.evaluatedCalibratedCamera();

    if (calibCams.contains(evalCamId))
    {
        calibCams.at(evalCamId) = evalCam;
    }
    else
    {
        calibCams.emplace(evalCamId, evalCam);
    }

    rig_.set({
        oldRig.referenceCameraId(),
        oldRig.camerasIntrinsics(),
        std::move(calibCams)
    });
}

void CalibrationController::onCameraCalibration(const MessageTaskP<CalibrationResult>& message)
{
    wxTheApp->CallAfter([this, message]() {
        cameraCalibration(message);
        });
}

//
void CalibrationController::cameraReevaluation(const MessageP<EvaluatedCalibratedCamera>& message)
{
    const Rig oldRig = rig_.get();
    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibCams = oldRig.calibratedCameras();
    const std::string& evalCamId = model_->getWorkingDatasetTag();
    const EvaluatedCalibratedCamera& evalCam = message.body().getPayload();

    if (calibCams.contains(evalCamId))
    {
        calibCams.at(evalCamId) = evalCam;
    }
    else
    {
        calibCams.emplace(evalCamId, evalCam);
    }

    rig_.set({
        oldRig.referenceCameraId(),
        oldRig.camerasIntrinsics(),
        std::move(calibCams)
    });
}

void CalibrationController::onCameraReevaluation(const MessageP<EvaluatedCalibratedCamera>& message)
{
    wxTheApp->CallAfter([this, message]() {
        cameraReevaluation(message);
        });
}

//
void CalibrationController::rigChanged()
{
    std::optional<CalibrationResult> calibRes = model_->getLastCalibrationResult();
    if (!calibRes.has_value())
        return;

    const Rig rig = rig_.get();
    const std::string cameraId = model_->getWorkingDatasetTag();
    const std::unordered_map<std::string, CameraIntrinsics>& camerasIntrinsics = rig.camerasIntrinsics();

    if (!camerasIntrinsics.contains(cameraId) || camerasIntrinsics.at(cameraId) != calibRes->usedCameraIntrinsics())
    {
        operationController_->setDataset(
            {},
            "",
            false
        );

        return;
    }
}

void CalibrationController::onRigChanged(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        rigChanged();
        });
}