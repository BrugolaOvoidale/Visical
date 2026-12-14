#pragma once
#include <memory>
#include <wx/panel.h>
#include "../../../../BaseView.hpp"


// Forward declarations
class wxCheckBox;
class wxBitmapButton;
class wxStaticBoxSizer;
class ParameterWidgetList;
class ParameterInfo;


class CalibrationSetup : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /**
     * @enum ParameterLocation
     * @brief Specifies which sub-panel container hosts a given set of parameters.
     */
    enum class ParameterLocation {
        SETUP,              ///< General configuration parameter block.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationSetup(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationSetup() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Explicitly toggles the state tracking system for auto calibrate on new dataset.
     * @param check True forces active tracking; false disables.
     */
    void CheckAutoCalibrateOnNewDataset(bool check = true);

    /**
     * @brief Queries the visual toggle check interaction element flag state tracker
     *  for auto-calibrate on new dataset.
     */
    bool IsAutoCalibrateOnNewDatasetChecked() const;

    /**
     * @brief Populates the parameter panels within the view.
     * @param params Vector containing configurations blocks.
     * @param where Identifies which target sub-panel layout hosts these parameters.
     */
    void SetParameters(
        const std::vector<std::shared_ptr<ParameterInfo>>& params,
        ParameterLocation where
    );

    /** @brief Updates a specific parameters inside the view tracker. */
    void UpdateParameter(const std::shared_ptr<ParameterInfo>& param);

    /** @brief Flags a parameter visually to notify users that it has unsaved edits. */
    void MarkParameterAsDirty(
        const wxString& paramId,
        const wxString& categoryId,
        bool isDirty
    );

    /** @brief Update the label according to the specified camera tag. */
    void UpdateCalibrationParametersLabel(const std::optional<wxString>& tag);

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnLoadSettings(wxCommandEvent& event);

    void OnSaveSettings(wxCommandEvent& event);

    void OnLoadModelConfig(wxCommandEvent& event);

    void OnSaveModelConfig(wxCommandEvent& event);

private:
    wxBitmapButton* m_loadConfig;

    wxBitmapButton* m_saveConfig;

    wxCheckBox* m_autoCalibOnNewDataset;

    wxBitmapButton* m_loadModelParams;

    wxBitmapButton* m_saveModelParams;

    wxStaticBoxSizer* m_camParamsBox;

    ParameterWidgetList* m_calibParamsList;
};