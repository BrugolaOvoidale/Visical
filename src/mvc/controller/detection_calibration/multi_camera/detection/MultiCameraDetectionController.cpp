#include "MultiCameraDetectionController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetupEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/controller/ControllerLogger.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/DetectionSettings.hpp>
#include <calibration/detector/ChessboardParameters.hpp>
#include <shared_object/SharedObject.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include "operation/MultiCameraDetectionOperationController.hpp"
#include "operation/MultiCameraImagePreprocessController.hpp"
#include "setup/MultiCameraDetectionSetupController.hpp"


MultiCameraDetectionController::MultiCameraDetectionController(
    DetectionPage* view,
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger),
    rig_(rig)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    if (!cameraManager)
        throw std::invalid_argument("cameraManager is nullptr");

    view_ = view;

    init(cameraManager);
}

MultiCameraDetectionController::~MultiCameraDetectionController() = default;

/////////////////////////////////////////////////////

std::vector<std::shared_ptr<EvaluatedFrameSet>> MultiCameraDetectionController::getEvaluatedFrameSets() const
{
    const std::map<EvaluatedFrameSetMap::Id, std::shared_ptr<EvaluatedFrameSet>> detectionResults = model_->detections().getAll();

    std::vector<std::shared_ptr<EvaluatedFrameSet>> evalSets;
    evalSets.reserve(detectionResults.size());

    for (const auto& [_, d] : detectionResults) evalSets.push_back(d);

    return evalSets;
}

/////////////////////////////////////////////////////

void MultiCameraDetectionController::init(const std::shared_ptr<CameraManager>& cameraManager)
{
    // View Events
    view_->Bind(GUI_SAVE_SETTINGS, &MultiCameraDetectionController::OnSaveSettings, this);
    view_->Bind(GUI_LOAD_MODEL_PARAMS, &MultiCameraDetectionController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SAVE_MODEL_PARAMS, &MultiCameraDetectionController::OnSaveModelConfigFile, this);
    view_->Bind(GUI_IMAGE_SOURCE_FILE, &MultiCameraDetectionController::OnImageSourceFile, this);
    view_->Bind(GUI_IMAGE_SOURCE_CAMERA, &MultiCameraDetectionController::OnImageSourceCamera, this);
    view_->Bind(GUI_IMAGE_PREPROC, &MultiCameraDetectionController::OnImagePreProcess, this);

    settings_ = std::make_unique<DetectionSettings>("multi_camera_detection");

    SharedObject<BoardGeometryConfiguration> dummyBoardGeometry(
        { BoardPattern::CHESSBOARD,
        std::make_shared<ChessboardParameters::Geometry>(1, 1, 1) }
    );

    // model_ = MultiCameraDetectionModel::create(
    model_ = std::make_shared<MultiCameraDetectionModel>(
        cameraManager,
        rig_,
        dummyBoardGeometry,
        std::static_pointer_cast<MessageLogger>(getLogger())
    );

    rig_.subscribe(MSG_OBJECT_CHANGED, &MultiCameraDetectionController::onRigChanged, this);

    ReloadRig();

    view_->Bind(GUI_LOAD_SETTINGS, &MultiCameraDetectionController::OnLoadSettings, this);

    setupController_ = std::make_unique<MultiCameraDetectionSetupController>(
        view_,
        dummyBoardGeometry,
        model_,
        getLogger()
    );

    imagePreprocessController_ = std::make_unique<MultiCameraImagePreprocessController>(
        view_->GetDetectionOperation()->GetCamerasPanel(),
        model_,
        getLogger()
    );

    operationController_ = std::make_unique<MultiCameraDetectionOperationController>(
        view_->GetDetectionOperation(),
        model_,
        rig_,
        getLogger()
    );

    LoadSettings();
}

void MultiCameraDetectionController::shutdownImpl()
{
    rig_.unsubscribe(MSG_OBJECT_CHANGED, &MultiCameraDetectionController::onRigChanged, this);

    setupController_->shutdown();

    imagePreprocessController_->shutdown();

    operationController_->shutdown();

    model_->shutdown();
}

void MultiCameraDetectionController::ReloadRig()
{
    CamerasPanel* camerasPanel = view_->GetDetectionOperation()->GetCamerasPanel();

    camerasPanel->RemoveAllCameras();
    camerasPanel->RemoveAllImageDisplay();

    Rig rig = model_->getRig();
    const std::vector<std::string>& camerasIds = rig.camerasIds();

    for (const auto& id : camerasIds)
    {
        camerasPanel->AddCamera(id);
        camerasPanel->AddImageDisplay(id);
    }

    camerasPanel->SelectCamera(camerasIds.front());
    camerasPanel->UseImageDisplay(camerasIds.front());

    camerasPanel->RefreshDisplay();
}

//
void MultiCameraDetectionController::LoadSettings()
{
    TaskResultP<DetectionPage::ImageSource> res = settings_->loadSettings();

    updateLogs(res.takeLogs());

    if (!res.isSuccess())
        return;

    operationController_->loadSettings();

    view_->SetImageSource(res.getPayload());
}

void MultiCameraDetectionController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void MultiCameraDetectionController::SaveSettings()
{
    TaskResult res = settings_->saveSettings(view_->GetImageSource());

    updateLogs(res.takeLogs());

    if (!res.isSuccess())
        return;

    operationController_->saveSettings();
}

void MultiCameraDetectionController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void MultiCameraDetectionController::LoadModelConfigFile()
{
    imagePreprocessController_->ReloadParameters();
}

void MultiCameraDetectionController::OnLoadModelConfigFile(wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void MultiCameraDetectionController::SaveModelConfigFile()
{
    imagePreprocessController_->ReloadParameters();
}

void MultiCameraDetectionController::OnSaveModelConfigFile(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}

//
void MultiCameraDetectionController::ImageSourceChanged(DetectionPage::ImageSource newSource)
{
    const DetectionModel::SessionType currSessionType = model_->sessionType();

    if (currSessionType == DetectionModel::SessionType::NONE)
    {
        view_->SetImageSource(newSource);
     
        return;
    }

    switch (newSource)
    {
    case DetectionPage::ImageSource::FILE:
        if (currSessionType == DetectionModel::SessionType::FILE)
            return;

        break;

    case DetectionPage::ImageSource::CAMERA:
        if (currSessionType == DetectionModel::SessionType::CAMERA)
            return;

        break;

    default:
        return;
    }

    const bool answer = view_->AskYesNo(
        "Changing session type will end current session, thus clearing all its data. "
        "Are you sure?"
    );

    if (answer)
    {
        model_->endSession();

        view_->SetImageSource(newSource);
    }
    else
    {
        switch (currSessionType)
        {
        case DetectionModel::SessionType::FILE:
            view_->SetImageSource(DetectionPage::ImageSource::FILE);

            break;

        case DetectionModel::SessionType::CAMERA:
            view_->SetImageSource(DetectionPage::ImageSource::CAMERA);

            break;

        default:
            break;
        }
    }
}

//
void MultiCameraDetectionController::OnImageSourceFile(const wxCommandEvent& event)
{
    ImageSourceChanged(DetectionPage::ImageSource::FILE);
}

//
void MultiCameraDetectionController::OnImageSourceCamera(const wxCommandEvent& event)
{
    ImageSourceChanged(DetectionPage::ImageSource::CAMERA);
}

//
void MultiCameraDetectionController::ImagePreProcess()
{
    imagePreprocessController_->OpenView();
}

void MultiCameraDetectionController::OnImagePreProcess(const wxCommandEvent& event)
{
    ImagePreProcess();
}

//
void MultiCameraDetectionController::onRigChanged(const Message& message)
{
    wxTheApp->CallAfter([this, message]() {
        ReloadRig();

        operationController_->RefreshUI();

        updateLogsMessage(message);
        });
}