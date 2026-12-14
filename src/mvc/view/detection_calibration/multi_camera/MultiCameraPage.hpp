#pragma once
#include <mvc/view/BaseView.hpp>
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>


// Forward declarations
class RigOverview;
class DetectionPage;
class MultiCameraCalibrationPage;


class MultiCameraPage : public BaseView, public MarkedNotebook
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraPage(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraPage() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the Rig overview panel. */
    RigOverview* GetRigOverview() const;

    /** @brief Returns a pointer to the Detection workflow step panel. */
    DetectionPage* GetDetectionPage() const;

    /** @brief Returns a pointer to the Calibration workflow step panel. */
    MultiCameraCalibrationPage* GetCalibrationPage() const;

private:
    void BuildUI();

private:
    RigOverview* m_rigOverview;
    
    DetectionPage* m_detectionPage;

    MultiCameraCalibrationPage* m_calibrationPage;
};