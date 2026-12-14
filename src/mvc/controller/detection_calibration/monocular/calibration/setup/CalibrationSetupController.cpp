#include "CalibrationSetupController.hpp"
#include <wx/app.h>
#include <UtilityFunctions.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModel.hpp>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/setup/CalibrationSetup.hpp>
#include <mvc/controller/BaseUtility.hpp>
#include <calibration/calibrator/CalibrationParametersRegistry.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include "CalibrationSetupSettings.hpp"


CalibrationSetupController::CalibrationSetupController(
    CalibrationSetup* view,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<CalibrationModel>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger),
    rig_(rig)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	view_ = view;

	model_ = model;

	init();
}

CalibrationSetupController::~CalibrationSetupController() = default;

///////////////////////////////////////////////////////

void CalibrationSetupController::init()
{
    settings_ = std::make_unique<CalibrationSetupSettings>("calibration");

    utility_ = std::make_unique<BaseUtility>();

    // View Events
    view_->Bind(GUI_LOAD_SETTINGS, &CalibrationSetupController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &CalibrationSetupController::OnSaveSettings, this);
    view_->Bind(GUI_LOAD_MODEL_PARAMS, &CalibrationSetupController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SAVE_MODEL_PARAMS, &CalibrationSetupController::OnSaveModelConfigFile, this);
    view_->Bind(GUI_SET_PARAM_VALUE, &CalibrationSetupController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &CalibrationSetupController::OnResetParam, this);

    model_->subscribe(MSG_NEW_DATASET, &CalibrationSetupController::onNewDataset, this);

    rig_.subscribe(MSG_OBJECT_CHANGED, &CalibrationSetupController::onRigChanged, this);

    LoadSettings();
}

void CalibrationSetupController::shutdownImpl()
{
    model_->unsubscribe(MSG_NEW_DATASET, &CalibrationSetupController::onNewDataset, this);

    rig_.unsubscribe(MSG_OBJECT_CHANGED, &CalibrationSetupController::onRigChanged, this);
}

void CalibrationSetupController::RefreshView()
{
    const Rig rig = rig_.get();

    const std::unordered_map<std::string, CameraIntrinsics>& camerasIntrinsics = rig.camerasIntrinsics();
    const std::string workingTag = model_->getWorkingDatasetTag();

    if (camerasIntrinsics.contains(workingTag))
    {
        view_->UpdateCalibrationParametersLabel(workingTag);

        const CameraIntrinsics& camIntrinsics = rig.camerasIntrinsics().at(workingTag);

        currDistortionType_ = camIntrinsics.distortionModel().type();
    }
    else
    {
        view_->UpdateCalibrationParametersLabel(std::nullopt);

        currDistortionType_ = DistortionModel::Type::TILTED;
    }

    ReloadParameters();
}

void CalibrationSetupController::ReloadParameters()
{
    std::vector<std::shared_ptr<ParameterInfo>> params = model_->getFilteredParams(CalibrationParametersRegistry::CATEGORY);
    UtilityFunctions::moveInto(model_->getFilteredParams(CalibrationParametersRegistry::CATEGORY_STANDARD), params);

    if (currDistortionType_ >= DistortionModel::Type::RATIONAL)
    {
        UtilityFunctions::moveInto(model_->getFilteredParams(CalibrationParametersRegistry::CATEGORY_RATIONAL), params);
    }

    if (currDistortionType_ >= DistortionModel::Type::THIN_PRISM)
    {
        UtilityFunctions::moveInto(model_->getFilteredParams(CalibrationParametersRegistry::CATEGORY_THIN_PRISM), params);
    }

    if (currDistortionType_ >= DistortionModel::Type::TILTED)
    {
        UtilityFunctions::moveInto(model_->getFilteredParams(CalibrationParametersRegistry::CATEGORY_TILTED), params);
    }

    view_->SetParameters(params, CalibrationSetup::ParameterLocation::SETUP);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
    }
}

//
void CalibrationSetupController::LoadSettings()
{
    TaskResultP<CalibrationSetupSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    view_->CheckAutoCalibrateOnNewDataset(loadRes.getPayload().autoCalibOnNewDataset);

    doLoadModelConfigFile(settings_->getParametersPath());
}

void CalibrationSetupController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void CalibrationSetupController::SaveSettings()
{
    CalibrationSetupSettings::DTO data;
    data.autoCalibOnNewDataset = view_->IsAutoCalibrateOnNewDatasetChecked();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.takeLogs());

    doSaveModelConfigFile(settings_->getParametersPath());
}

void CalibrationSetupController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void CalibrationSetupController::doLoadModelConfigFile(const std::string& filePath)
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

void CalibrationSetupController::LoadModelConfigFile()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadModelConfigFile(wxFilePath.value().ToStdString());
}

void CalibrationSetupController::OnLoadModelConfigFile(const wxCommandEvent& event)
{
    LoadModelConfigFile();
}

//
void CalibrationSetupController::doSaveModelConfigFile(const std::string& filePath)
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

void CalibrationSetupController::SaveModelConfigFile()
{
    wxString message = "Save .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    const std::string filePath = wxFilePath.value().ToStdString();

    doSaveModelConfigFile(filePath);
}

void CalibrationSetupController::OnSaveModelConfigFile(const wxCommandEvent& event)
{
    SaveModelConfigFile();
}

//
void CalibrationSetupController::EditParam(const ParameterChangedEvent& event)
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

void CalibrationSetupController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void CalibrationSetupController::ResetParam(const ParameterEvent& event)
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

void CalibrationSetupController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}

//
void CalibrationSetupController::onRigChanged(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        RefreshView();
        });

    updateLogsMessage(message);
}

//
void CalibrationSetupController::onNewDataset(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        RefreshView();
        });

    updateLogsMessage(message);
}