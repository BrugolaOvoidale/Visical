#include "MultiCameraEvaluationController.hpp"
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelConfigFrame.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginParametersFrame.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPluginParametersFrameEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/PluginPreviewWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <evaluator/PluginContextInfo.hpp>
#include <evaluator/PluginInfo.hpp>
#include <mvc/controller/detection_calibration/common/EvaluationSettings.hpp>
#include <mvc/controller/detection_calibration/common/EvaluationUtility.hpp>


MultiCameraEvaluationController::MultiCameraEvaluationController(
    DetectionOperation* view,
    const std::shared_ptr<MultiCameraDetectionModel>& model,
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

MultiCameraEvaluationController::~MultiCameraEvaluationController() = default;

///////////////////////////////////////////

void MultiCameraEvaluationController::loadSettings()
{
    {
        TaskResult loadRes = settings_->loadSettings();

        updateLogs(loadRes.getLogs());

        if (loadRes.isSuccess())
        {
            {
                TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(settings_->getEntryPluginsPath());

                updateLogs(res.takeLogs());

                if (res.isSuccess())
                {
                    settings_->setEntryPluginsPath(settings_->getEntryPluginsPath());

                    TaskResult loadRes = model_->loadEntryPlugins(res.getPayload());

                    updateLogs(loadRes.takeLogs());
                }
            }

            {
                TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(settings_->getSequencePluginsPath());

                updateLogs(res.takeLogs());

                if (res.isSuccess())
                {
                    settings_->setSequencePluginsPath(settings_->getSequencePluginsPath());

                    TaskResult loadRes = model_->loadSequencePlugins(res.getPayload());

                    updateLogs(loadRes.takeLogs());
                }
            }
        }
    }

    ////

    {
        TaskResult loadRes = monocularSettings_->loadSettings();

        updateLogs(loadRes.takeLogs());

        if (loadRes.isSuccess())
        {
            std::vector<DetectionModelProxy> detectors = model_->getAllDetectors();

            {
                TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> uRes = utility_->loadEvaluationPlugins(monocularSettings_->getEntryPluginsPath());

                updateLogs(uRes.takeLogs());

                if (uRes.isSuccess())
                {
                    std::vector<DatasetEvaluationEngine::PluginDTO> plugins = uRes.takePayload();

                    for (const auto& d : detectors)
                    {
                        TaskResult eRes = d.evaluationEngine().loadEntryPlugins(plugins);

                        updateLogs(eRes.takeLogs());
                    }

                    model_->setDefaultDetectorEntryPlugins(std::move(plugins));
                }
            }

            {
                TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> uRes = utility_->loadEvaluationPlugins(monocularSettings_->getSequencePluginsPath());

                updateLogs(uRes.takeLogs());

                if (uRes.isSuccess())
                {
                    std::vector<DatasetEvaluationEngine::PluginDTO> plugins = uRes.takePayload();

                    for (const auto& d : detectors)
                    {
                        TaskResult eRes = d.evaluationEngine().loadSequencePlugins(plugins);

                        updateLogs(eRes.takeLogs());
                    }

                    model_->setDefaultDetectorSequencePlugins(std::move(plugins));
                }
            }
        }
    }

    RefreshUI();
}

void MultiCameraEvaluationController::saveSettings()
{
    {
        TaskResult saveRes = settings_->saveSettings();

        updateLogs(saveRes.getLogs());

        if (saveRes.isSuccess())
        {
            saveRes = EvaluationUtility::saveEvaluationPlugins(
                settings_->getEntryPluginsPath(),
                model_->getEntryPlugins()
            );

            updateLogs(saveRes.getLogs());

            saveRes = EvaluationUtility::saveEvaluationPlugins(
                settings_->getSequencePluginsPath(),
                model_->getSequencePlugins()
            );

            updateLogs(saveRes.getLogs());
        }
    }

    ////

    {
        TaskResult saveRes = monocularSettings_->saveSettings();

        updateLogs(saveRes.takeLogs());

        if (saveRes.isSuccess())
        {
            saveRes = EvaluationUtility::saveEvaluationPlugins(
                monocularSettings_->getEntryPluginsPath(),
                model_->getDefaultDetectorEntryPlugins()
            );

            updateLogs(saveRes.getLogs());

            saveRes = EvaluationUtility::saveEvaluationPlugins(
                monocularSettings_->getSequencePluginsPath(),
                model_->getDefaultDetectorSequencePlugins()
            );

            updateLogs(saveRes.getLogs());
        }
    }

    RefreshUI();
}

///////////////////////////////////////////

void MultiCameraEvaluationController::init()
{
    settings_ = std::make_unique<EvaluationSettings>("multi_camera_detection", "detection_settings.json");

    monocularSettings_ = std::make_unique<EvaluationSettings>("multi_camera_detection/monocular", "detection_settings.json");

    entryEvalConfigView_ = new EvaluationPanelConfigFrame(view_, "Available plugins - Entry");

    sequenceEvalConfigView_ = new EvaluationPanelConfigFrame(view_, "Available plugins - Sequence");

    pluginParametersView_ = new EvaluationPluginParametersFrame(view_, wxID_ANY, "Plugin parameters");

    utility_ = std::make_unique<EvaluationUtility>();

    // Event bindings
    EvaluationPanel* evaluationPanel = view_->GetEvaluationPanel();

    view_->GetEvaluationPanel()->Bind(GUI_ENABLE_DISABLE_EVAL_PLUGIN, &MultiCameraEvaluationController::OnEnablePlugin, this);
    evaluationPanel->Bind(GUI_SET_THRESHOLD_EVAL_PLUGIN, &MultiCameraEvaluationController::OnChangePluginThreshold, this);
    evaluationPanel->Bind(GUI_OPEN_PLUGIN_PARAMS, &MultiCameraEvaluationController::OnOpenPluginParameters, this);

    evaluationPanel->Bind(GUI_ENTRY_LOAD_PLUGINS, &MultiCameraEvaluationController::OnLoadEntryPlugins, this);
    evaluationPanel->Bind(GUI_ENTRY_SAVE_PLUGINS, &MultiCameraEvaluationController::OnSaveEntryPlugins, this);
    evaluationPanel->Bind(GUI_ENTRY_OPEN_CONFIG, &MultiCameraEvaluationController::OnEntryOpenConfig, this);
    evaluationPanel->Bind(GUI_ENTRY_GLOBAL_THR, &MultiCameraEvaluationController::OnChangeGlobalEntryThreshold, this);
    entryEvalConfigView_->Bind(GUI_ADD_PLUGIN, &MultiCameraEvaluationController::OnEntryAddPlugin, this);
    entryEvalConfigView_->Bind(GUI_REMOVE_PLUGIN, &MultiCameraEvaluationController::OnEntryRemovePlugin, this);

    evaluationPanel->Bind(GUI_SEQUENCE_LOAD_PLUGINS, &MultiCameraEvaluationController::OnLoadSequencePlugins, this);
    evaluationPanel->Bind(GUI_SEQUENCE_SAVE_PLUGINS, &MultiCameraEvaluationController::OnSaveSequencePlugins, this);
    evaluationPanel->Bind(GUI_SEQUENCE_OPEN_CONFIG, &MultiCameraEvaluationController::OnSequenceOpenConfig, this);
    evaluationPanel->Bind(GUI_SEQUENCE_GLOBAL_THR, &MultiCameraEvaluationController::OnChangeGlobalSequenceThreshold, this);
    sequenceEvalConfigView_->Bind(GUI_ADD_PLUGIN, &MultiCameraEvaluationController::OnSequenceAddPlugin, this);
    sequenceEvalConfigView_->Bind(GUI_REMOVE_PLUGIN, &MultiCameraEvaluationController::OnSequenceRemovePlugin, this);

    pluginParametersView_->Bind(GUI_SET_PLUGIN_PARAM_VALUE, &MultiCameraEvaluationController::OnEditPluginParameter, this);
    pluginParametersView_->Bind(GUI_RESET_PLUGIN_PARAM, &MultiCameraEvaluationController::OnResetPluginParameter, this);

    CamerasPanel* camerasPanel = view_->GetCamerasPanel();
    camerasPanel->Bind(GUI_SHOW_ALL_DISPLAY, &MultiCameraEvaluationController::OnUINeedRefresh, this);
    camerasPanel->Bind(GUI_CAMERA_CHANGED, &MultiCameraEvaluationController::OnUINeedRefresh, this);
}

void MultiCameraEvaluationController::shutdownImpl()
{
}

std::optional<DatasetEvaluationEngineProxy> MultiCameraEvaluationController::getCurrentEvaluationEngine() const
{
    CamerasPanel* camerasPanel = view_->GetCamerasPanel();
    const bool isShowAll = camerasPanel->IsShowAll();

    std::optional<DatasetEvaluationEngineProxy> engine;

    if (isShowAll)
    {
        engine = std::static_pointer_cast<DatasetEvaluationEngine>(model_);
    }
    else
    {
        std::optional<DetectionModelProxy> detector = model_->getDetector(camerasPanel->GetSelectedCamera().ToStdString());

        if (detector.has_value())
            engine = detector->evaluationEngine();
    }

    return engine;
}

void MultiCameraEvaluationController::AppendPlugins(
    const std::vector<std::shared_ptr<PluginContextInfo>>& plugins,
    EvaluationPanel::PluginLocation where)
{
    EvaluationPanelConfigFrame* configView = where == EvaluationPanel::PluginLocation::PER_ENTRY ? entryEvalConfigView_ : sequenceEvalConfigView_;

    configView->EnableAllPluginsPreview();

    for (const auto& ctx : plugins)
    {
        view_->GetEvaluationPanel()->AppendPlugin(ctx, where);
        configView->DisablePluginPreview(ctx->getPluginInfo()->id().data());
    }
}

void MultiCameraEvaluationController::RefreshUI()
{
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    {
        EvaluationPanel* evaluationPanel = view_->GetEvaluationPanel();

        evaluationPanel->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        entryEvalConfigView_->SetPlugins(engine->getAvailableEntryPlugins());
        AppendPlugins(engine->getEntryPlugins(), EvaluationPanel::PluginLocation::PER_ENTRY);

        evaluationPanel->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
        sequenceEvalConfigView_->SetPlugins(engine->getAvailableSequencePlugins());
        AppendPlugins(engine->getSequencePlugins(), EvaluationPanel::PluginLocation::PER_SEQUENCE);
    }

    {
        std::shared_ptr<PluginContextInfo> plugin = engine->getPluginContext(pluginParametersView_->GetName().ToStdString());
        if (plugin)
        {
            std::shared_ptr<ParameterOwnerInfo> pluginParamOwner = plugin->getParameterOwnerView();
            const std::vector<std::shared_ptr<ParameterInfo>> params = pluginParamOwner->getFilteredParams();

            pluginParametersView_->SetParameters(params);

            for (const auto& p : params)
            {
                const std::string& pName = p->name();
                const std::string& pCategory = p->category();

                pluginParametersView_->MarkParameterAsDirty(pName, pCategory, pluginParamOwner->isParameterDirty(pName, pCategory));
            }
        }
    }
}

//
void MultiCameraEvaluationController::EnablePlugin(const wxCommandEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const bool isEnabled = static_cast<bool>(event.GetInt());
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    TaskResult res = engine->enablePlugin(pluginId, isEnabled);

    if (!isEnabled)
    {
        view_->GetEvaluationPanel()->ClearPlugin(pluginId);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::OnEnablePlugin(wxCommandEvent& event)
{
    EnablePlugin(event);
}

//
void MultiCameraEvaluationController::OpenPluginParameters(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    std::shared_ptr<PluginContextInfo> plugin = engine->getPluginContext(pluginId);
    if (!plugin) return;

    std::shared_ptr<ParameterOwnerInfo> pluginParamOwner = plugin->getParameterOwnerView();
    const std::vector<std::shared_ptr<ParameterInfo>> params = pluginParamOwner->getFilteredParams();

    pluginParametersView_->SetParameters(params);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCategory = p->category();

        pluginParametersView_->MarkParameterAsDirty(pName, pCategory, pluginParamOwner->isParameterDirty(pName, pCategory));
    }

	pluginParametersView_->SetTitle("Plugin parameters - " + plugin->getPluginInfo()->name());
	pluginParametersView_->SetName(wxPluginId);
    pluginParametersView_->Open();
}

void MultiCameraEvaluationController::OnOpenPluginParameters(wxCommandEvent& event)
{
    OpenPluginParameters(event);
}

//
void MultiCameraEvaluationController::EntryAddPlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    TaskResult res = engine->registerEntryPlugin(pluginId);

    if (res.isSuccess())
    {
        std::shared_ptr<PluginContextInfo> ctx = engine->getPluginContext(pluginId);
        if (!ctx)
            return;

        view_->GetEvaluationPanel()->AppendPlugin(ctx, EvaluationPanel::PluginLocation::PER_ENTRY);
        entryEvalConfigView_->DisablePluginPreview(wxPluginId);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::OnEntryAddPlugin(const wxCommandEvent& event)
{
    EntryAddPlugin(event);
}

//
void MultiCameraEvaluationController::EntryRemovePlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    engine->unregisterEntryPlugin(pluginId);

    view_->GetEvaluationPanel()->RemovePlugin(wxPluginId);

    entryEvalConfigView_->EnablePluginPreview(wxPluginId);
}

void MultiCameraEvaluationController::OnEntryRemovePlugin(const wxCommandEvent& event)
{
    EntryRemovePlugin(event);
}

//
void MultiCameraEvaluationController::doLoadEntryPlugins(const std::string& filePath)
{
    TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

        if (view_->GetCamerasPanel()->IsShowAll())
            settings_->setEntryPluginsPath(filePath);

        view_->GetEvaluationPanel()->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        TaskResult loadRes = engine->loadEntryPlugins(res.getPayload());

        AppendPlugins(engine->getEntryPlugins(), EvaluationPanel::PluginLocation::PER_ENTRY);

        updateLogs(loadRes.takeLogs());
    }
}

void MultiCameraEvaluationController::LoadEntryPlugins()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->GetEvaluationPanel()->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadEntryPlugins(wxFilePath.value().ToStdString());
}

void MultiCameraEvaluationController::OnLoadEntryPlugins(const wxCommandEvent& event)
{
    LoadEntryPlugins();
}

//
void MultiCameraEvaluationController::doSaveEntryPlugins(const std::string& filePath)
{
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();
    std::vector<std::shared_ptr<PluginContextInfo>> plugins = engine->getEntryPlugins();

    TaskResult res = utility_->saveEvaluationPlugins(filePath, plugins);

    if (res.isSuccess())
    {
        if (view_->GetCamerasPanel()->IsShowAll())
            settings_->setEntryPluginsPath(filePath);

        view_->GetEvaluationPanel()->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        AppendPlugins(plugins, EvaluationPanel::PluginLocation::PER_ENTRY);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::SaveEntryPlugins()
{
    wxString message = "Save .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->GetEvaluationPanel()->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doSaveEntryPlugins(wxFilePath.value().ToStdString());
}

void MultiCameraEvaluationController::OnSaveEntryPlugins(const wxCommandEvent& event)
{
    SaveEntryPlugins();
}

//
void MultiCameraEvaluationController::EntryOpenConfig()
{
    entryEvalConfigView_->Open();
}

void MultiCameraEvaluationController::OnEntryOpenConfig(const wxCommandEvent& event)
{
    EntryOpenConfig();
}

//
void MultiCameraEvaluationController::SequenceAddPlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    TaskResult res = engine->registerSequencePlugin(pluginId);

    if (res.isSuccess())
    {
        std::shared_ptr<PluginContextInfo> ctx = engine->getPluginContext(pluginId);
        if (!ctx)
            return;

        view_->GetEvaluationPanel()->AppendPlugin(ctx, EvaluationPanel::PluginLocation::PER_SEQUENCE);
        sequenceEvalConfigView_->DisablePluginPreview(wxPluginId);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::OnSequenceAddPlugin(const wxCommandEvent& event)
{
    SequenceAddPlugin(event);
}

//
void MultiCameraEvaluationController::SequenceRemovePlugin(const wxCommandEvent& event)
{
    const wxString& wxPluginId = event.GetString();
    const std::string pluginId = wxPluginId.ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    engine->unregisterSequencePlugin(pluginId);

    view_->GetEvaluationPanel()->RemovePlugin(wxPluginId);

    sequenceEvalConfigView_->EnablePluginPreview(wxPluginId);
}

void MultiCameraEvaluationController::OnSequenceRemovePlugin(const wxCommandEvent& event)
{
    SequenceRemovePlugin(event);
}

//
void MultiCameraEvaluationController::doLoadSequencePlugins(const std::string& filePath)
{
    TaskResultP<std::vector<DatasetEvaluationEngine::PluginDTO>> res = utility_->loadEvaluationPlugins(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

        if (view_->GetCamerasPanel()->IsShowAll())
            settings_->setSequencePluginsPath(filePath);

        view_->GetEvaluationPanel()->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

        TaskResult loadRes = engine->loadSequencePlugins(res.getPayload());

        AppendPlugins(engine->getSequencePlugins(), EvaluationPanel::PluginLocation::PER_SEQUENCE);

        updateLogs(loadRes.takeLogs());
    }
}

void MultiCameraEvaluationController::LoadSequencePlugins()
{
    wxString message = "Open .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->GetEvaluationPanel()->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadSequencePlugins(wxFilePath.value().ToStdString());
}

void MultiCameraEvaluationController::OnLoadSequencePlugins(const wxCommandEvent& event)
{
    LoadSequencePlugins();
}

//
void MultiCameraEvaluationController::doSaveSequencePlugins(const std::string& filePath)
{
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();
    std::vector<std::shared_ptr<PluginContextInfo>> plugins = engine->getSequencePlugins();

    TaskResult res = utility_->saveEvaluationPlugins(filePath, plugins);

    if (res.isSuccess())
    {
        if (view_->GetCamerasPanel()->IsShowAll())
            settings_->setSequencePluginsPath(filePath);

        view_->GetEvaluationPanel()->RemoveAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

        AppendPlugins(plugins, EvaluationPanel::PluginLocation::PER_SEQUENCE);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::SaveSequencePlugins()
{
    wxString message = "Save .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->GetEvaluationPanel()->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    const std::string filePath = wxFilePath.value().ToStdString();

}

void MultiCameraEvaluationController::OnSaveSequencePlugins(const wxCommandEvent& event)
{
    SaveSequencePlugins();
}

//
void MultiCameraEvaluationController::SequenceOpenConfig()
{
    sequenceEvalConfigView_->Open();
}

void MultiCameraEvaluationController::OnSequenceOpenConfig(const wxCommandEvent& event)
{
    SequenceOpenConfig();
}

//
void MultiCameraEvaluationController::ChangePluginThreshold(const wxCommandEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const double threshold = static_cast<double>(event.GetInt());
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    TaskResult res = engine->setPluginThreshold(pluginId, threshold);

    updateLogs(res.takeLogs());
}

void MultiCameraEvaluationController::OnChangePluginThreshold(const wxCommandEvent& event)
{
    ChangePluginThreshold(event);
}

//
void MultiCameraEvaluationController::ChangeGlobalEntryThreshold(const wxCommandEvent& event)
{
    const double threshold = static_cast<double>(event.GetInt());

    view_->GetEvaluationPanel()->UpdateAllPluginsThreshold(threshold, EvaluationPanel::PluginLocation::PER_ENTRY);

    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();
    engine->setGlobalEntryPluginsThreshold(threshold);
}

void MultiCameraEvaluationController::OnChangeGlobalEntryThreshold(const wxCommandEvent& event)
{
    ChangeGlobalEntryThreshold(event);
}

//
void MultiCameraEvaluationController::ChangeGlobalSequenceThreshold(const wxCommandEvent& event)
{
    const double threshold = static_cast<double>(event.GetInt());

    view_->GetEvaluationPanel()->UpdateAllPluginsThreshold(threshold, EvaluationPanel::PluginLocation::PER_SEQUENCE);

    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();
    engine->setGlobalSequencePluginsThreshold(threshold);
}

void MultiCameraEvaluationController::OnChangeGlobalSequenceThreshold(const wxCommandEvent& event)
{
    ChangeGlobalSequenceThreshold(event);
}

//
void MultiCameraEvaluationController::EditPluginParameter(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string pluginId = event.GetString().ToStdString();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    std::shared_ptr<PluginContextInfo> plugin = engine->getPluginContext(pluginId);
    if (!plugin) return;

    TaskResult setRes;
    if (auto* stringVal = std::get_if<wxString>(&value))
    {
        setRes = engine->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            (*stringVal).ToStdString()
        );
    }
    else if (auto* intVal = std::get_if<int>(&value))
    {
        setRes = engine->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            *intVal
        );
    }
    else if (auto* doubleVal = std::get_if<double>(&value))
    {
        setRes = engine->setPluginParameter(
            pluginId,
            parameterId,
            categoryId,
            *doubleVal
        );
    }
    else if (auto* boolVal = std::get_if<bool>(&value))
    {
        setRes = engine->setPluginParameter(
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

void MultiCameraEvaluationController::OnEditPluginParameter(const ParameterChangedEvent& event)
{
    EditPluginParameter(event);
}

//
void MultiCameraEvaluationController::ResetPluginParameter(const ParameterEvent& event)
{
    const std::string pluginId = event.GetString().ToStdString();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    std::optional<DatasetEvaluationEngineProxy> engine = getCurrentEvaluationEngine();

    std::shared_ptr<PluginContextInfo> plugin = engine->getPluginContext(pluginId);
    if (!plugin) return;

    TaskResult resetRes = engine->resetPluginParameter(pluginId, parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        std::shared_ptr<ParameterOwnerInfo> pluginParamOwner = plugin->getParameterOwnerView();

        pluginParametersView_->UpdateParameter(pluginParamOwner->getParameter(parameterId, categoryId));
        pluginParametersView_->MarkParameterAsDirty(parameterId, categoryId, pluginParamOwner->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.takeLogs());
}

void MultiCameraEvaluationController::OnResetPluginParameter(const ParameterEvent& event)
{
    ResetPluginParameter(event);
}

//
void MultiCameraEvaluationController::OnUINeedRefresh(wxCommandEvent& event)
{
    RefreshUI();

    event.Skip();
}