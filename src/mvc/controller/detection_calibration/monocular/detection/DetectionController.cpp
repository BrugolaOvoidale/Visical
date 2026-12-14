#include "DetectionController.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetupEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/controller/ControllerLogger.hpp>
#include <calibration/detector/ChessboardParameters.hpp>
#include "setup/DetectionSetupController.hpp"
#include "operation/DetectionOperationController.hpp"
#include "operation/ImagePreprocessController.hpp"
#include "DetectionSettings.hpp"


DetectionController::DetectionController(
    DetectionPage* view,
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    if (!cameraManager)
        throw std::invalid_argument("cameraManager is nullptr");

    view_ = view;

    init(cameraManager, rig);
}

DetectionController::~DetectionController() = default;

/////////////////////////////////////////////////////

std::vector<std::shared_ptr<EvaluatedBoard>> DetectionController::getEvaluatedBoards() const
{
    const std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>> detectionResults = model_->detections().getAll();

    std::vector<std::shared_ptr<EvaluatedBoard>> evalBoards;
    evalBoards.reserve(detectionResults.size());

    for (const auto& [_, d] : detectionResults) evalBoards.push_back(d->evaluatedBoard());

    return evalBoards;
}

/////////////////////////////////////////////////////

void DetectionController::init(
    const std::shared_ptr<CameraManager>& cameraManager,
    const SharedObject<Rig>& rig)
{
    // View Events
    view_->Bind(GUI_LOAD_SETTINGS, &DetectionController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &DetectionController::OnSaveSettings, this);
    view_->Bind(GUI_LOAD_MODEL_PARAMS, &DetectionController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SAVE_MODEL_PARAMS, &DetectionController::OnSaveModelConfigFile, this);
    view_->Bind(GUI_IMAGE_SOURCE_FILE, &DetectionController::OnImageSourceFile, this);
    view_->Bind(GUI_IMAGE_SOURCE_CAMERA, &DetectionController::OnImageSourceCamera, this);
    view_->Bind(GUI_IMAGE_PREPROC, &DetectionController::OnImagePreProcess, this);
    
    settings_ = std::make_unique<DetectionSettings>("detection");

    SharedObject<BoardGeometryConfiguration> dummyBoardGeometry(
        { BoardPattern::CHESSBOARD,
        std::make_shared<ChessboardParameters::Geometry>(1, 1, 1) }
    );

    model_ = DetectionModel::create(
        cameraManager,
        rig,
        dummyBoardGeometry,
        std::static_pointer_cast<MessageLogger>(getLogger())
    );

    setupController_ = std::make_unique<DetectionSetupController>(
        view_->GetDetectionSetup(),
        dummyBoardGeometry,
        std::static_pointer_cast<ParameterOwner>(model_),
        getLogger()
    );

    imagePreprocessController_ = std::make_unique<ImagePreprocessController>(
        std::static_pointer_cast<ParameterOwner>(model_),
        getLogger()
    );

    operationController_ = std::make_unique<DetectionOperationController>(
        view_->GetDetectionOperation(),
        model_,
        cameraManager,
        getLogger()
    );

    LoadSettings();
}

void DetectionController::shutdownImpl()
{
    setupController_->shutdown();

    imagePreprocessController_->shutdown();

    operationController_->shutdown();

    model_->shutdown();
}

//
void DetectionController::LoadSettings()
{
    TaskResultP<DetectionPage::ImageSource> res = settings_->loadSettings();

    updateLogs(res.takeLogs());

    if (!res.isSuccess())
        return;

    operationController_->loadSettings();

    view_->SetImageSource(res.getPayload());
}

void DetectionController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void DetectionController::SaveSettings()
{
    TaskResult res = settings_->saveSettings(view_->GetImageSource());

    updateLogs(res.takeLogs());

    if (!res.isSuccess())
        return;

    operationController_->saveSettings();
}

void DetectionController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void DetectionController::LoadModelConfigFile()
{
    imagePreprocessController_->ReloadParameters();
}

void DetectionController::OnLoadModelConfigFile( wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void DetectionController::SaveModelConfigFile()
{
    imagePreprocessController_->ReloadParameters();
}

void DetectionController::OnSaveModelConfigFile(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}

//
void DetectionController::ImageSourceChanged(DetectionPage::ImageSource newSource)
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
void DetectionController::OnImageSourceFile(const wxCommandEvent& event)
{
    ImageSourceChanged(DetectionPage::ImageSource::FILE);
}

//
void DetectionController::OnImageSourceCamera(const wxCommandEvent& event)
{
    ImageSourceChanged(DetectionPage::ImageSource::CAMERA);
}

//
void DetectionController::ImagePreProcess()
{
    imagePreprocessController_->OpenView();
}

void DetectionController::OnImagePreProcess(const wxCommandEvent& event)
{
    ImagePreProcess();
}