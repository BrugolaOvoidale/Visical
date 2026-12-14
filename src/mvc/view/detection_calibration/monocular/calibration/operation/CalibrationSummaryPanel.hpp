#pragma once
#include <memory>
#include <wx/panel.h>


// Forward declarations
class wxStaticText;
class wxBitmapButton;
class wxCommandEvent;
class ParameterWidgetList;
class BusyOverlay;
class ParameterInfo;


class CalibrationSummaryPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    enum class ParameterLocation {
        CAMERA_MATRIX,
        DISTORTION_MODEL,
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationSummaryPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationSummaryPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void SetCalibrationError(double error);

    /** @brief  */
    void SetParameters(
        const std::vector<std::shared_ptr<ParameterInfo>>& params,
        ParameterLocation where
    );

    void IdleMode();

    void BusyMode();

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnSaveCalibration(wxCommandEvent& event);

private:
    wxBitmapButton* m_saveCalibrationBtn;

    wxStaticText* m_calibrationError;

    ParameterWidgetList* m_camMatrixParamsList;

    ParameterWidgetList* m_distModelParamsList;

    BusyOverlay* m_busyOverlayCamMatrix;

    BusyOverlay* m_busyOverlayDistModel;
};