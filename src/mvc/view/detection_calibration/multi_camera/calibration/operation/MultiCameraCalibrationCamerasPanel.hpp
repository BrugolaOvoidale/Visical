#pragma once
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>


class MultiCameraCalibrationCamerasPanel : public CamerasPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationCamerasPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraCalibrationCamerasPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Explicitly toggles the state for 3D render of the calibrated rig. */
    void Check3DRig(bool check = true);

    /** @brief Convienence method helper utility wrapper function shortcut disabling rig 3D render. */
    void Uncheck3DRig() { Check3DRig(false); }

    /**
     * @brief Queries the visual toggle check interaction element flag state tracker.
     * @return Current status configuration matching interface active flags.
     */
    bool Is3DRigChecked() const;

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void On3DRig(wxCommandEvent& event);

private:
    wxToggleButton* m_3DRigBtn;

};