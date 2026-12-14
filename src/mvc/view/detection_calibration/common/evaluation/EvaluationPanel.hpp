#pragma once
#include <memory>
#include <wx/panel.h>
#include <mvc/view/BaseView.hpp>


// Forward declarations
class wxBitmapButton;
class wxButton;
class wxSpinCtrl;
class EvaluationPluginWidgetList;
class EvaluationPanelConfigFrame;
class PluginContextInfo;
class PluginResult;


/**
 * @class EvaluationPanel
 * @brief A custom wxPanel designed to manage, display, and configure evaluation pipelines.
 *
 * This panel is split layout-wise and logically into two main scopes defined by PluginLocation:
 * 
 * 1. Per-Entry: Configurations/Plugins operating on single entry.
 * 
 * 2. Per-Sequence: Configurations/Plugins operating on a sequence of entries as a whole.
 */
class EvaluationPanel : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /**
     * @enum PluginLocation
     * @brief Context scope identifier specifying where a plugin is applied within the UI.
     */
    enum class PluginLocation {
        PER_ENTRY,      ///< Plugin is assigned to the 'per-entry' scope.
        PER_SEQUENCE    ///< Plugin is assigned to the 'per-sequence' scope.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    EvaluationPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

	~EvaluationPanel() = default;

    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Checks if the "Show Debugging Plugin Output" toggle or radio is currently selected. */
    bool IsShowDebPluginSelected() const;

    /**
     * @brief Selects and highlights a specific plugin within a target scope list.
     * @param pluginId Unique identifier of the plugin.
     * @param where Target list scope (Entry or Sequence).
     * @return true if found and selected successfully.
     */
    bool SetSelectedDebPlugin(const wxString& pluginId, PluginLocation where);

    /**
     * @brief Retrieves the ID and location scope of the currently selected debug plugin.
     * @return An optional pair containing the Plugin ID string and its PluginLocation if selected,
     * otherwise std::nullopt.
     */
    std::optional<std::pair<wxString, PluginLocation>> GetSelectedDebPlugin() const;

    /**
     * @brief Enables or disables execution/interaction for a specific plugin.
     * @param pluginId Unique identifier of the plugin.
     * @param enable If true, activates the plugin; if false, deactivates it.
     */
    void EnablePlugin(
        const wxString& pluginId,
        bool enable = true
    );

    /** @brief Explicit shortcut to disable a plugin interface. @see EnablePlugin */
    void DisablePlugin(const wxString& pluginId) { EnablePlugin(pluginId, false); }

    /**
     * @brief Re-renders or updates the contextual presentation metadata of a plugin entry.
     * @param pluginCtx Shared pointer holding current state and configuration details.
     */
    void UpdatePlugin(const std::shared_ptr<PluginContextInfo>& pluginCtx);

    /**
     * @brief Dispatches calculation results (e.g., pass/fail indicators) to a plugin's UI view row.
     * @param pluginResult Shared pointer containing algorithmic analysis output.
     */
    void UpdatePluginResult(const std::shared_ptr<PluginResult>& pluginResult);

    /**
     * @brief Uniformly modifies the alert/warning threshold entry for all active elements in a scope.
     * @param threshold Floating point value threshold.
     * @param where Target list scope (Entry or Sequence).
     */
    void UpdateAllPluginsThreshold(
        double threshold,
        PluginLocation where
    );

    /**
     * @brief Appends a new plugin row/item representation into the designated UI listing.
     * @param pluginCtx Target plugin metadata context block.
     * @param where Target list scope defining which sub-view list receives the element.
     */
    void AppendPlugin(
        const std::shared_ptr<PluginContextInfo>& pluginCtx,
        PluginLocation where
    );

    /** @brief Resets visual output fields inside a specified plugin row. */
    void ClearPlugin(const wxString& toClearId);

    /** @brief Resets visual components for all elements in a given layout scope. */
    void ClearAllPlugins(PluginLocation where);

    /** @brief Erases and deconstructs a plugin widget entry row out of the user interface by its string ID. */
    void RemovePlugin(const wxString& toRemoveId);

    /** @brief Wipes out all plugin rows inside a designated UI category block list. */
    void RemoveAllPlugins(PluginLocation where);

private:
    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnEntryOpenConfigFrame(wxCommandEvent& event);

    void OnEntrySelectPlugin(wxCommandEvent& event);

    void OnEntryShowDebResult(wxCommandEvent& event);

    void OnEntryLoadPlugins(wxCommandEvent& event);

    void OnEntrySavePlugins(wxCommandEvent& event);

    void OnEntryGlobalThr(wxCommandEvent& event);


    void OnSequenceOpenConfigFrame(wxCommandEvent& event);

    void OnSequenceSelectPlugin(wxCommandEvent& event);

    void OnSequenceShowDebResult(wxCommandEvent& event);

    void OnSequenceLoadPlugins(wxCommandEvent& event);

    void OnSequenceSavePlugins(wxCommandEvent& event);

    void OnSequenceGlobalThr(wxCommandEvent& event);

private:
    wxBitmapButton* m_loadEntryPlugins;

    wxBitmapButton* m_saveEntryPlugins;

    wxBitmapButton* m_configEntryPlugins;

    wxButton* m_applyGlobalEntryThr;

    wxSpinCtrl* m_globalEntryThr;

    EvaluationPluginWidgetList* m_entryPluginsList;


    wxBitmapButton* m_loadEntrySeqPlugins;

    wxBitmapButton* m_saveEntrySeqPlugins;

    wxBitmapButton* m_configEntrySeqPlugins;

    wxButton* m_applyGlobalEntrySeqThr;

    wxSpinCtrl* m_globalEntrySeqThr;

    EvaluationPluginWidgetList* m_entrySequencePluginsList;
};