#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>


// Forward declarations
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
 * @brief Controller managing dataset evaluation workflows, plugins, and UI events.
 */
class EvaluationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs an evaluation controller and initializes its subsystems.
     * @param view Associated evaluation UI panel.
     * @param model Shared evaluation engine providing data and business logic.
     * @param moduleDir Directory path for module resources.
     * @param settingsFile Path to the controller settings file.
     * @param logger Optional logger instance.
     */
    EvaluationController(
        EvaluationPanel* view,
        const std::shared_ptr<DatasetEvaluationEngine>& model,
        const std::string& moduleDir,
        const std::string& settingsFile,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~EvaluationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
    
    /** * @brief Load Settings. */
    void loadSettings();
    
    /** * @brief Save Settings. */
    void saveSettings();

private:
    void init(
        const std::string& moduleDir,
        const std::string& settingsFile
    );

    void shutdownImpl() override;

    /**
     * @brief Registers plugins into the UI panel.
     * @param plugins List of plugin contexts to add.
     * @param where Specifies the panel section.
     */
    void AppendPlugins(
        const std::vector<std::shared_ptr<PluginContextInfo>>& plugins,
        EvaluationPanel::PluginLocation where
    );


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

private:
    // The data source and business logic.
    std::shared_ptr<DatasetEvaluationEngine> model_;

    // The UI panel.
    EvaluationPanel* view_;

    // The UI panel.
    EvaluationPanelConfigFrame* entryEvalConfigView_;

    // The UI panel.
    EvaluationPanelConfigFrame* sequenceEvalConfigView_;

    // The UI panel.
    EvaluationPluginParametersFrame* pluginParametersView_;

    // Configuration.
    std::unique_ptr<EvaluationSettings> settings_;

    // Helper functions.
    std::unique_ptr<EvaluationUtility> utility_;
};