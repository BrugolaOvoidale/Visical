#include "MultiCameraDetectionSetupController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetup.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/setup/DetectionSetupController.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/setup/GeometryController.hpp>
#include "MultiCameraDetectionParametersController.hpp"


MultiCameraDetectionSetupController::MultiCameraDetectionSetupController(
    DetectionPage* view,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<MultiCameraDetectionModel>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	view_ = view;

	init(boardGeometry, model);
}

MultiCameraDetectionSetupController::~MultiCameraDetectionSetupController() = default;

///////////////////////////////////////////////////////

void MultiCameraDetectionSetupController::init(
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<MultiCameraDetectionModel>& model)
{
    geometryController_ = std::make_unique<GeometryController>(
        view_->GetDetectionSetup()->GetGeometryPanel(),
        boardGeometry,
        "multi_camera_detection",
        getLogger()
    );

    detectionParametersController_ = std::make_unique<MultiCameraDetectionParametersController>(
        view_,
        boardGeometry,
        model,
        getLogger()
    );

    view_->Bind(GUI_LOAD_SETTINGS, &MultiCameraDetectionSetupController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &MultiCameraDetectionSetupController::OnSaveSettings, this);
    view_->Bind(GUI_LOAD_MODEL_PARAMS, &MultiCameraDetectionSetupController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SAVE_MODEL_PARAMS, &MultiCameraDetectionSetupController::OnSaveModelConfigFile, this);

    LoadModelConfigFile();
}

void MultiCameraDetectionSetupController::shutdownImpl()
{
    geometryController_->shutdown();

    detectionParametersController_->shutdown();
}

//
void MultiCameraDetectionSetupController::OnLoadSettings(wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void MultiCameraDetectionSetupController::OnSaveSettings(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}

//
void MultiCameraDetectionSetupController::LoadModelConfigFile()
{
    geometryController_->loadSettings();

    detectionParametersController_->loadSettings();
}

void MultiCameraDetectionSetupController::OnLoadModelConfigFile(wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void MultiCameraDetectionSetupController::SaveModelConfigFile()
{
    geometryController_->saveSettings();

    detectionParametersController_->saveSettings();
}

void MultiCameraDetectionSetupController::OnSaveModelConfigFile(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}