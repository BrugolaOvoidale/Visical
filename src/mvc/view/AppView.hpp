#pragma once
#include <wx/frame.h>
#include "BaseView.hpp"


// Forward declarations
class CalibrationWorkflowView;


/**
 * @brief Top-level frame managing the calibration application user interface.
 *
 * Serves as the main application window and container for the calibration
 * workflow view and debug window triggers.
 */
class AppView : public BaseView, public wxFrame
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs the workflow frame and initializes UI components.
     * @param title The text displayed in the window title bar.
     * @param startShowed If true, immediately calls Show() to render the window.
     */
    AppView(
        const wxString& title,
        bool startShowed = true
    );

    ~AppView() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the workflow panel. */
    CalibrationWorkflowView* GetCalibrationWorkflow() const;

private:
    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnShowDebugFrame(wxCommandEvent& event);

    void OnClose(wxEvent& event);

    void OnAbout(wxCommandEvent& event);

private:
    CalibrationWorkflowView* m_calibrationWorkflowNotebook;
};
