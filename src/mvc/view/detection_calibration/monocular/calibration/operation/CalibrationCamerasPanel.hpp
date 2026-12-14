#pragma once
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>


class CalibrationCamerasPanel : public CamerasPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationCamerasPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationCamerasPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Explicitly toggles the state tracking system for active real-time undistortion previewing.
     * @param check True forces active tracking; false disables mathematical matrix correction mapping.
     */
    void CheckUndistort(bool check = true);

    /** @brief Convienence method helper utility wrapper function shortcut disabling active undistortion previewing. */
    void UncheckUndistort() { CheckUndistort(false); }

    /**
     * @brief Queries the visual toggle check interaction element flag state tracker.
     * @return Current status configuration matching interface active flags.
     */
    bool IsUndistortChecked() const;

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnUndistort(wxCommandEvent& event);

private:
    wxToggleButton* m_undistortBtn;

};