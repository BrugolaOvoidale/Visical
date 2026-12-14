#pragma once
#include <wx/panel.h>


// Forward declarations
class wxStaticText;
class wxBitmapButton;
class wxCommandEvent;
class MultiCameraCalibrationSummaryNotebook;
class MultiCameraCalibrationResult;


class MultiCameraCalibrationSummary : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationSummary(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraCalibrationSummary() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void SetCalibrationError(double error);

    /** @brief  */
    void ClearResult();

    /** @brief  */
    MultiCameraCalibrationSummaryNotebook* GetSummaryNotebook();

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnSaveCalibration(wxCommandEvent& event);

private:
    wxBitmapButton* m_saveCalibrationBtn;

    wxStaticText* m_calibrationError;

    MultiCameraCalibrationSummaryNotebook* m_camerasNotebook;
};