#include "MultiCameraCalibrationSetupController.hpp"
#include <wx/app.h>
#include <UtilityFunctions.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModel.hpp>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/setup/CalibrationSetup.hpp>
#include <mvc/controller/detection_calibration/monocular/calibration/setup/CalibrationSetupSettings.hpp>
#include <mvc/controller/BaseUtility.hpp>
#include <calibration/calibrator/MultiCameraCalibrationParametersRegistry.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <shared_object/SharedObjectMessages.hpp>


MultiCameraCalibrationSetupController::MultiCameraCalibrationSetupController(
    CalibrationSetup* view,
    const std::shared_ptr<ParameterOwner>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	view_ = view;

	model_ = model;

	init();
}

MultiCameraCalibrationSetupController::~MultiCameraCalibrationSetupController() = default;

///////////////////////////////////////////////////////

void MultiCameraCalibrationSetupController::init()
{
    settings_ = std::make_unique<CalibrationSetupSettings>("multi_camera_calibration");

    utility_ = std::make_unique<BaseUtility>();

    // Event bindings
    view_->Bind(GUI_LOAD_SETTINGS, &MultiCameraCalibrationSetupController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &MultiCameraCalibrationSetupController::OnSaveSettings, this);
    view_->Bind(GUI_SET_PARAM_VALUE, &MultiCameraCalibrationSetupController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &MultiCameraCalibrationSetupController::OnResetParam, this);

    LoadSettings();
}

void MultiCameraCalibrationSetupController::shutdownImpl()
{
}

void MultiCameraCalibrationSetupController::ReloadParameters()
{
    std::vector<std::shared_ptr<ParameterInfo>> params = model_->getFilteredParams(MultiCameraCalibrationParametersRegistry::CATEGORY);

    view_->SetParameters(params, CalibrationSetup::ParameterLocation::SETUP);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
    }
}

//
void MultiCameraCalibrationSetupController::LoadSettings()
{
    TaskResultP<CalibrationSetupSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    view_->CheckAutoCalibrateOnNewDataset(loadRes.getPayload().autoCalibOnNewDataset);

    doLoadModelConfigFile(settings_->getParametersPath());
}

void MultiCameraCalibrationSetupController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void MultiCameraCalibrationSetupController::SaveSettings()
{
    CalibrationSetupSettings::DTO data;
    data.autoCalibOnNewDataset = view_->IsAutoCalibrateOnNewDatasetChecked();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.takeLogs());

    doSaveModelConfigFile(settings_->getParametersPath());

}

void MultiCameraCalibrationSetupController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void MultiCameraCalibrationSetupController::doLoadModelConfigFile(const std::string& filePath)
{
    TaskResultP<std::vector<ParameterOwner::DTO>> res = utility_->loadModelParams(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        settings_->setParametersPath(filePath);

        TaskResult setRes = model_->setParameters(res.getPayload());

        model_->saveParameters();

        ReloadParameters();

        updateLogs(setRes.takeLogs());
    }
}

void MultiCameraCalibrationSetupController::LoadModelConfigFile()
{
    wxString message = "Open Calibration parameters .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadModelConfigFile(wxFilePath.value().ToStdString());
}

void MultiCameraCalibrationSetupController::OnLoadModelConfigFile(const wxCommandEvent& event)
{
    LoadModelConfigFile();
}

//
void MultiCameraCalibrationSetupController::doSaveModelConfigFile(const std::string& filePath)
{
    TaskResult res = utility_->saveModelParams(filePath, model_->getFilteredParams());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        model_->saveParameters();

        settings_->setParametersPath(filePath);

        ReloadParameters();
    }
}

void MultiCameraCalibrationSetupController::SaveModelConfigFile()
{
    wxString message = "Save Calibration parameters to.json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    const std::string filePath = wxFilePath.value().ToStdString();

    doSaveModelConfigFile(filePath);
}

void MultiCameraCalibrationSetupController::OnSaveModelConfigFile(const wxCommandEvent& event)
{
    SaveModelConfigFile();
}

//
void MultiCameraCalibrationSetupController::EditParam(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<ParameterInfo> param = model_->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult setRes;
    if (auto* stringVal = std::get_if<wxString>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            (*stringVal).ToStdString()
        );
    }
    else if (auto* intVal = std::get_if<int>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *intVal
        );
    }
    else if (auto* doubleVal = std::get_if<double>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *doubleVal
        );
    }
    else if (auto* boolVal = std::get_if<bool>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *boolVal
        );
    }
    else
    {
        setRes = model_->executeCommand(
            parameterId,
            categoryId
        );
    }

    if (!setRes.isSuccess())
    {
        view_->UpdateParameter(param);
    }
    else
    {
        view_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }
}

void MultiCameraCalibrationSetupController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void MultiCameraCalibrationSetupController::ResetParam(const ParameterEvent& event)
{
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<ParameterInfo> param = model_->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult resetRes = model_->resetParameter(parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        view_->UpdateParameter(param);

        view_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.getLogs());
}

void MultiCameraCalibrationSetupController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}
