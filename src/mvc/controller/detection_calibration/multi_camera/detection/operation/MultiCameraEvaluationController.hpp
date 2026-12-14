#pragma once
#include <mvc/model/detection_calibration/DatasetEvaluationEngineProxy.hpp>
#include <mvc/controller/BaseController.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>


// Forward declarations
class DetectionOperation;
class MultiCameraDetectionModel;
class DatasetEvaluationEngine;
class Settings;
class EvaluationSettings;
class EvaluationUtility;
class EvaluationPanelConfigFrame;
class EvaluationPluginParametersFrame;
class PluginContextInfo;
class ParameterChangedEvent;
class ParameterEvent;
class wxCommandEvent;


/**
 * @brief Controller managing multi-camera dataset evaluation workflows, plugins, and UI events.
 */
class MultiCameraEvaluationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraEvaluationController(
        DetectionOperation* view,
        const std::shared_ptr<MultiCameraDetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraEvaluationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
    
    /** * @brief Load settings */
    void loadSettings();

    /** * @brief Save settings */
    void saveSettings();

private:
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    //
    std::optional<DatasetEvaluationEngineProxy> getCurrentEvaluationEngine() const;

    /**
     * @brief Registers plugins into the UI panel.
     * @param plugins List of plugin contexts to add.
     * @param where Specifies the panel section.
     */
    void AppendPlugins(
        const std::vector<std::shared_ptr<PluginContextInfo>>& plugins,
        EvaluationPanel::PluginLocation where
    );

    //
    void RefreshUI();


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Enable/disable plugin
    void EnablePlugin(const wxCommandEvent& event);
    void OnEnablePlugin(wxCommandEvent& event);

    // Open plugin parameters frame
    void OpenPluginParameters(const wxCommandEvent& event);
    void OnOpenPluginParameters(wxCommandEvent& event);

    // Add entry plugin
    void EntryAddPlugin(const wxCommandEvent& event);
    void OnEntryAddPlugin(const wxCommandEvent& event);

    // Remove entry plugin
    void EntryRemovePlugin(const wxCommandEvent& event);
    void OnEntryRemovePlugin(const wxCommandEvent& event);

    // Load entry plugins from file
    void doLoadEntryPlugins(const std::string& filePath);
    void LoadEntryPlugins();
    void OnLoadEntryPlugins(const wxCommandEvent& event);

    // Save entry plugins to file
    void doSaveEntryPlugins(const std::string& filePath);
    void SaveEntryPlugins();
    void OnSaveEntryPlugins(const wxCommandEvent& event);

    // Open Entry config frame
    void EntryOpenConfig();
    void OnEntryOpenConfig(const wxCommandEvent& event);

    // Add entry sequence plugin
    void SequenceAddPlugin(const wxCommandEvent& event);
    void OnSequenceAddPlugin(const wxCommandEvent& event);

    // Remove entry sequence plugin
    void SequenceRemovePlugin(const wxCommandEvent& event);
    void OnSequenceRemovePlugin(const wxCommandEvent& event);

    // Load entry sequence plugins from file
    void doLoadSequencePlugins(const std::string& filePath);
    void LoadSequencePlugins();
    void OnLoadSequencePlugins(const wxCommandEvent& event);

    // Save entry sequence plugins to file
    void doSaveSequencePlugins(const std::string& filePath);
    void SaveSequencePlugins();
    void OnSaveSequencePlugins(const wxCommandEvent& event);

    // Open Sequence config frame
    void SequenceOpenConfig();
    void OnSequenceOpenConfig(const wxCommandEvent& event);

    // Change plugin threshold
    void ChangePluginThreshold(const wxCommandEvent& event);
    void OnChangePluginThreshold(const wxCommandEvent& event);

    // Change global single entry plugin threshold
    void ChangeGlobalEntryThreshold(const wxCommandEvent& event);
    void OnChangeGlobalEntryThreshold(const wxCommandEvent& event);

    // Change global entry sequence check threshold
    void ChangeGlobalSequenceThreshold(const wxCommandEvent& event);
    void OnChangeGlobalSequenceThreshold(const wxCommandEvent& event);

    // Edit plugin parameter value
    void EditPluginParameter(const ParameterChangedEvent& event);
    void OnEditPluginParameter(const ParameterChangedEvent& event);

    // Reset plugin parameter value
    void ResetPluginParameter(const ParameterEvent& event);
    void OnResetPluginParameter(const ParameterEvent& event);

    //
    void OnUINeedRefresh(wxCommandEvent& event);

private:
    // The data source and business logic.
    std::shared_ptr<MultiCameraDetectionModel> model_;

    // The UI panel.
    DetectionOperation* view_;

    // The UI panel.
    EvaluationPanelConfigFrame* entryEvalConfigView_;

    // The UI panel.
    EvaluationPanelConfigFrame* sequenceEvalConfigView_;

    // The UI panel.
    EvaluationPluginParametersFrame* pluginParametersView_;

    // Configuration.
    std::unique_ptr<EvaluationSettings> settings_;

    // Configuration.
    std::unique_ptr<EvaluationSettings> monocularSettings_;

    // Helper functions.
    std::unique_ptr<EvaluationUtility> utility_;
};