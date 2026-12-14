#pragma once
#include <memory>
#include <wx/panel.h>


// Forward declarations
class wxStaticText;
class wxToggleButton;
class wxCommandEvent;
class ParameterWidgetList;
class BusyOverlay;
class ParameterInfo;


class MultiCameraCalibrationSummaryPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    enum class ParameterLocation {
        ROTATION,
        TRANSLATION,
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationSummaryPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraCalibrationSummaryPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void SetCalibrationError(double error);

    /** @brief  */
    void SetBaseline(double baseline);

    /** @brief  */
    void SetParameters(
        const std::vector<std::shared_ptr<ParameterInfo>>& params,
        ParameterLocation where
    );

    /** @brief  */
    void ShowEulerAngles(bool show = true);

    void IdleMode();

    void BusyMode();

private:
    void BuildUI();

    void RefreshRotationParameters();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    //
    void OnShowEulerAngles(wxCommandEvent& event);

private:
    wxStaticText* m_calibrationError;

    wxStaticText* m_baseline;

    wxToggleButton* m_showEulerAngles;

    ParameterWidgetList* m_rotationParamsList;

    std::vector<std::shared_ptr<ParameterInfo>> m_rotationsParams;

    ParameterWidgetList* m_transalationParamsList;

    BusyOverlay* m_busyOverlayTranslation;

    BusyOverlay* m_busyOverlayRotation;
};