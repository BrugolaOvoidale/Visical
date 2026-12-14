#pragma once
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>


// Forward declarations
class DetectionPage;
class CalibrationPage;


class MonocularPage : public MarkedNotebook
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MonocularPage(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MonocularPage() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the Detection workflow step panel. */
    DetectionPage* GetDetectionPage() const;

    /** @brief Returns a pointer to the Calibration workflow step panel. */
    CalibrationPage* GetCalibrationPage() const;

private:
    void BuildUI();

private:
    DetectionPage* m_detectionPage;

    CalibrationPage* m_calibrationPage;
};