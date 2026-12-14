#include "DetectionSetupController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetup.hpp>
#include "GeometryController.hpp"
#include "DetectionParametersController.hpp"


DetectionSetupController::DetectionSetupController(
	DetectionSetup* view,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<ParameterOwner>& model,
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

DetectionSetupController::~DetectionSetupController() = default;

///////////////////////////////////////////////////////

void DetectionSetupController::init(
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<ParameterOwner>& model)
{
    geometryController_ = std::make_unique<GeometryController>(
        view_->GetGeometryPanel(),
        boardGeometry,
        "detection",
        getLogger()
    );

    detectionParametersController_ = std::make_unique<DetectionParametersController>(
        view_->GetDetectionParametersPanel(),
        boardGeometry,
        model,
        getLogger()
    );

    view_->Bind(GUI_LOAD_SETTINGS, &DetectionSetupController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &DetectionSetupController::OnSaveSettings, this);
    view_->Bind(GUI_LOAD_MODEL_PARAMS, &DetectionSetupController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SAVE_MODEL_PARAMS, &DetectionSetupController::OnSaveModelConfigFile, this);

    LoadModelConfigFile();
}

void DetectionSetupController::shutdownImpl()
{
    geometryController_->shutdown();

    detectionParametersController_->shutdown();
}

//
void DetectionSetupController::OnLoadSettings(wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void DetectionSetupController::OnSaveSettings(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}

//
void DetectionSetupController::LoadModelConfigFile()
{
    geometryController_->loadSettings();

    detectionParametersController_->loadSettings();
}

void DetectionSetupController::OnLoadModelConfigFile(wxCommandEvent& event)
{
    LoadModelConfigFile();

    event.Skip();
}

//
void DetectionSetupController::SaveModelConfigFile()
{
    geometryController_->saveSettings();

    detectionParametersController_->saveSettings();
}

void DetectionSetupController::OnSaveModelConfigFile(wxCommandEvent& event)
{
    SaveModelConfigFile();

    event.Skip();
}