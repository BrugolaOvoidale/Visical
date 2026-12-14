#include "EvaluationController.hpp"
#include <mvc/model/detection_calibration/DatasetEvaluationEngine.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelConfigFrame.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginParametersFrame.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginParametersFrameEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/PluginPreviewWidgetEvents.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <evaluator/PluginContextInfo.hpp>
#include <evaluator/PluginInfo.hpp>
#include "EvaluationSettings.hpp"
#include "EvaluationUtility.hpp"


EvaluationController::EvaluationController(
	EvaluationPanel* view,
	const std::shared_ptr<DatasetEvaluationEngine>& model,
    const std::string& moduleDir,
    const std::string& settingsFile,
    const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	view_ = view;

	model_ = model;

	init(moduleDir, settingsFile);
}

EvaluationController::~EvaluationController() = default;

///////////////////////////////////////////

void EvaluationController::loadSettings()
{
    TaskResult loadRes = settings_->loadSettings();

    updateLogs(loadRes.getLogs());

    if (!loadRes.isSuccess())
        return;

    doLoadEntryPlugins(settings_->getEntryPluginsPath());

    doLoadSequencePlugins(settings_->getSequencePluginsPath());
}

void EvaluationController::saveSettings()
{
    TaskResult saveRes = settings_->saveSettings();

    updateLogs(saveRes.getLogs());

    if (!saveRes.isSuccess())
        return;

    doSaveEntryPlugins(settings_->getEntryPluginsPath());

    doSaveSequencePlugins(settings_->getSequencePluginsPath());
}

///////////////////////////////////////////

void EvaluationController::init(
    const std::string& moduleDir,
    const std::string& settingsFile)
{
    settings_ = std::make_unique<EvaluationSettings>(moduleDir, settingsFile);

    entryEvalConfigView_ = new EvaluationPanelConfigFrame(view_, "Available plugins - Entry");
    entryEvalConfigView_->SetPlugins(model_->getAvailableEntryPlugins());

    sequenceEvalConfigView_ = new EvaluationPanelConfigFrame(view_, "Available plugins - Sequence");
    sequenceEvalConfigView_->SetPlugins(model_->getAvailableSequencePlugins());

    pluginParametersView_ = new EvaluationPluginParametersFrame(view_, wxID_ANY, "Plugin parameters");

    utility_ = std::make_unique<EvaluationUtility>();

    // Event bindings
    view_->Bind(GUI_ENABLE_DISABLE_EVAL_PLUGIN, &EvaluationController::OnEnablePlugin, this);
    view_->Bind(GUI_SET_THRESHOLD_EVAL_PLUGIN, &EvaluationController::OnChangePluginThreshold, this);
    view_->Bind(GUI_OPEN_PLUGIN_PARAMS, &EvaluationController::OnOpenPluginParameters, this);

    view_->Bind(GUI_ENTRY_LOAD_PLUGINS, &EvaluationController::OnLoadEntryPlugins, this);
    view_->Bind(GUI_ENTRY_SAVE_PLUGINS, &EvaluationController::OnSaveEntryPlugins, this);
    view_->Bind(GUI_ENTRY_OPEN_CONFIG, &EvaluationController::OnEntryOpenConfig, this);
    view_->Bind(GUI_ENTRY_GLOBAL_THR, &EvaluationController::OnChangeGlobalEntryThreshold, this);
    entryEvalConfigView_->Bind(GUI_ADD_PLUGIN, &EvaluationController::OnEntryAddPlugin, this);
    entryEvalConfigView_->Bind(GUI_REMOVE_PLUGIN, &EvaluationController::OnEntryRemovePlugin, this);

    view_->Bind(GUI_SEQUENCE_LOAD_PLUGINS, &EvaluationController::OnLoadSequencePlugins, this);
    view_->Bind(GUI_SEQUENCE_SAVE_PLUGINS, &EvaluationController::OnSaveSequencePlugins, this);
    view_->Bind(GUI_SEQUENCE_OPEN_CONFIG, &EvaluationController::OnSequenceOpenConfig, this);
    view_->Bind(GUI_SEQUENCE_GLOBAL_THR, &EvaluationController::OnChangeGlobalSequenceThreshold, this);
    sequenceEvalConfigView_->Bind(GUI_ADD_PLUGIN, &EvaluationController::OnSequenceAddPlugin, this);
    sequenceEvalConfigView_->Bind(GUI_REMOVE_PLUGIN, &EvaluationController::OnSequenceRemovePlugin, this);

    pluginParametersView_->Bind(GUI_SET_PLUGIN_PARAM_VALUE, &EvaluationController::OnEditPluginParameter, this);
    pluginParametersView_->Bind(GUI_RESET_PLUGIN_PARAM, &EvaluationController::OnResetPluginParameter, this);
}

void EvaluationController::shutdownImpl()
{
    view_->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    view_->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
}

void EvaluationController::AppendPlugins(
    const std::vector<std::shared_ptr<PluginContextInfo>>& plugins,
    EvaluationPanel::PluginLocation where)
{
    EvaluationPanelConfigFrame* configView = where == EvaluationPanel::PluginLocation::PER_ENTRY ? entryEvalConfigView_ : sequenceEvalConfigView_;

    configView->EnableAllPluginsPreview();

    for (const auto& ctx : plugins)
    {
        view_->AppendPlugin(ctx, where);
        configView->DisablePluginPreview(ctx->getPluginInfo()->id().data());
    }
}

//
void EvaluationController::EnablePlugin(const wxCommandEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const bool isEnabled = static_cast<bool>(event.GetInt());

    TaskResult res = model_->enablePlugin(pluginId, isEnabled);

    if (!isEnabled)
    {
        view_->ClearPlugin(pluginId);
    }

    updateLogs(res.takeLogs());
}

void EvaluationController::OnEnablePlugin(wxCommandEvent& event)
{
    EnablePlugin(event);
}

//
void EvaluationController::OpenPluginParameters(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();

    std::shared_ptr<PluginContextInfo> plugin = model_->getPluginContext(pluginId);
    if (!plugin) return;

    pluginParametersView_->SetParameters(plugin->getParameterOwnerView()->getFilteredParams());
	pluginParametersView_->SetTitle("Plugin parameters - " + plugin->getPluginInfo()->name());
	pluginParametersView_->SetName(wxPluginId);
    pluginParametersView_->Open();
}

void EvaluationController::OnOpenPluginParameters(wxCommandEvent& event)
{
    OpenPluginParameters(event);
}

//
void EvaluationController::EntryAddPlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();

    TaskResult res = model_->registerEntryPlugin(pluginId);

    if (res.isSuccess())
    {
        std::shared_ptr<PluginContextInfo> ctx = model_->getPluginContext(pluginId);
        if (!ctx)
            return;

        view_->AppendPlugin(ctx, EvaluationPanel::PluginLocation::PER_ENTRY);
        entryEvalConfigView_->DisablePluginPreview(wxPluginId);
    }

    updateLogs(res.takeLogs());
}

void EvaluationController::OnEntryAddPlugin(const wxCommandEvent& event)
{
    EntryAddPlugin(event);
}

//
void EvaluationController::EntryRemovePlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();

    model_->unregisterEntryPlugin(pluginId);

    view_->RemovePlugin(wxPluginId);

    entryEvalConfigView_->EnablePluginPreview(wxPluginId);
}

void EvaluationController::OnEntryRemovePlugin(const wxCommandEvent& event)
{
    EntryRemovePlugin(event);
}

//
void EvaluationController::doLoadEntryPlugins(const std::string& filePath)
{
    TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        settings_->setEntryPluginsPath(filePath);

        view_->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        TaskResult loadRes = model_->loadEntryPlugins(res.getPayload());

        AppendPlugins(model_->getEntryPlugins(), EvaluationPanel::PluginLocation::PER_ENTRY);

        updateLogs(loadRes.takeLogs());
    }
}

void EvaluationController::LoadEntryPlugins()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadEntryPlugins(wxFilePath.value().ToStdString());
}

void EvaluationController::OnLoadEntryPlugins(const wxCommandEvent& event)
{
    LoadEntryPlugins();
}

//
void EvaluationController::doSaveEntryPlugins(const std::string& filePath)
{
    std::vector<std::shared_ptr<PluginContextInfo>> plugins = model_->getEntryPlugins();

    TaskResult res = utility_->saveEvaluationPlugins(filePath, plugins);

    if (res.isSuccess())
    {
        settings_->setEntryPluginsPath(filePath);

        view_->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        AppendPlugins(plugins, EvaluationPanel::PluginLocation::PER_ENTRY);
    }

    updateLogs(res.takeLogs());
}

void EvaluationController::SaveEntryPlugins()
{
    wxString message = "Save .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doSaveEntryPlugins(wxFilePath.value().ToStdString());
}

void EvaluationController::OnSaveEntryPlugins(const wxCommandEvent& event)
{
    SaveEntryPlugins();
}

//
void EvaluationController::EntryOpenConfig()
{
    entryEvalConfigView_->Open();
}

void EvaluationController::OnEntryOpenConfig(const wxCommandEvent& event)
{
    EntryOpenConfig();
}

//
void EvaluationController::SequenceAddPlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();

    TaskResult res = model_->registerSequencePlugin(pluginId);

    if (res.isSuccess())
    {
        std::shared_ptr<PluginContextInfo> ctx = model_->getPluginContext(pluginId);
        if (!ctx)
            return;

        view_->AppendPlugin(ctx, EvaluationPanel::PluginLocation::PER_SEQUENCE);
        sequenceEvalConfigView_->DisablePluginPreview(wxPluginId);
    }

    updateLogs(res.takeLogs());
}

void EvaluationController::OnSequenceAddPlugin(const wxCommandEvent& event)
{
    SequenceAddPlugin(event);
}

//
void EvaluationController::SequenceRemovePlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();

    model_->unregisterSequencePlugin(pluginId);

    view_->RemovePlugin(wxPluginId);

    sequenceEvalConfigView_->EnablePluginPreview(wxPluginId);
}

void EvaluationController::OnSequenceRemovePlugin(const wxCommandEvent& event)
{
    SequenceRemovePlugin(event);
}

//
void EvaluationController::doLoadSequencePlugins(const std::string& filePath)
{
    TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        settings_->setSequencePluginsPath(filePath);

        view_->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

        TaskResult loadRes = model_->loadSequencePlugins(res.getPayload());

        AppendPlugins(model_->getSequencePlugins(), EvaluationPanel::PluginLocation::PER_SEQUENCE);

        updateLogs(loadRes.takeLogs());
    }
}

void EvaluationController::LoadSequencePlugins()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadSequencePlugins(wxFilePath.value().ToStdString());
}

void EvaluationController::OnLoadSequencePlugins(const wxCommandEvent& event)
{
    LoadSequencePlugins();
}

//
void EvaluationController::doSaveSequencePlugins(const std::string& filePath)
{
    std::vector<std::shared_ptr<PluginContextInfo>> plugins = model_->getSequencePlugins();

    TaskResult res = utility_->saveEvaluationPlugins(filePath, plugins);

    if (res.isSuccess())
    {
        settings_->setSequencePluginsPath(filePath);

        view_->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

        AppendPlugins(plugins, EvaluationPanel::PluginLocation::PER_SEQUENCE);
    }

    updateLogs(res.takeLogs());
}

void EvaluationController::SaveSequencePlugins()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    const std::string filePath = wxFilePath.value().ToStdString();

}

void EvaluationController::OnSaveSequencePlugins(const wxCommandEvent& event)
{
    SaveSequencePlugins();
}

//
void EvaluationController::SequenceOpenConfig()
{
    sequenceEvalConfigView_->Open();
}

void EvaluationController::OnSequenceOpenConfig(const wxCommandEvent& event)
{
    SequenceOpenConfig();
}

//
void EvaluationController::ChangePluginThreshold(const wxCommandEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const double threshold = static_cast<double>(event.GetInt());

    TaskResult res = model_->setPluginThreshold(pluginId, threshold);

    updateLogs(res.takeLogs());
}

void EvaluationController::OnChangePluginThreshold(const wxCommandEvent& event)
{
    ChangePluginThreshold(event);
}

//
void EvaluationController::ChangeGlobalEntryThreshold(const wxCommandEvent& event)
{
    const double threshold = static_cast<double>(event.GetInt());

    view_->UpdateAllPluginsThreshold(threshold, EvaluationPanel::PluginLocation::PER_ENTRY);

    model_->setGlobalEntryPluginsThreshold(threshold);
}

void EvaluationController::OnChangeGlobalEntryThreshold(const wxCommandEvent& event)
{
    ChangeGlobalEntryThreshold(event);
}

//
void EvaluationController::ChangeGlobalSequenceThreshold(const wxCommandEvent& event)
{
    const double threshold = static_cast<double>(event.GetInt());

    view_->UpdateAllPluginsThreshold(threshold, EvaluationPanel::PluginLocation::PER_SEQUENCE);

    model_->setGlobalSequencePluginsThreshold(threshold);
}

void EvaluationController::OnChangeGlobalSequenceThreshold(const wxCommandEvent& event)
{
    ChangeGlobalSequenceThreshold(event);
}

//
void EvaluationController::EditPluginParameter(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string pluginId = event.GetString().ToStdString();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<PluginContextInfo> plugin = model_->getPluginContext(pluginId);
    if (!plugin) return;

    TaskResult setRes;
    if (auto* stringVal = std::get_if<wxString>(&value))
    {
        setRes = model_->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            (*stringVal).ToStdString()
        );
    }
    else if (auto* intVal = std::get_if<int>(&value))
    {
        setRes = model_->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            *intVal
        );
    }
    else if (auto* doubleVal = std::get_if<double>(&value))
    {
        setRes = model_->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            *doubleVal
        );
    }
    else if (auto* boolVal = std::get_if<bool>(&value))
    {
        setRes = model_->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            *boolVal
        );
    }
    else
    {
        // TODO: plugin command
    }

    std::shared_ptr<ParameterOwnerInfo> pluginParamOwner = plugin->getParameterOwnerView();

    if (!setRes.isSuccess())
    {
        pluginParametersView_->UpdateParameter(pluginParamOwner->getParameter(parameterId, categoryId));
    }

    pluginParametersView_->MarkParameterAsDirty(parameterId, categoryId, pluginParamOwner->isParameterDirty(parameterId, categoryId));
}

void EvaluationController::OnEditPluginParameter(const ParameterChangedEvent& event)
{
    EditPluginParameter(event);
}

//
void EvaluationController::ResetPluginParameter(const ParameterEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<PluginContextInfo> plugin = model_->getPluginContext(pluginId);
    if (!plugin) return;

    TaskResult resetRes = model_->resetPluginParameter(pluginId, parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        std::shared_ptr<ParameterOwnerInfo> pluginParamOwner = plugin->getParameterOwnerView();

        pluginParametersView_->UpdateParameter(pluginParamOwner->getParameter(parameterId, categoryId));
        pluginParametersView_->MarkParameterAsDirty(parameterId, categoryId, pluginParamOwner->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.takeLogs());
}

void EvaluationController::OnResetPluginParameter(const ParameterEvent& event)
{
    ResetPluginParameter(event);
}
