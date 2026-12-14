#pragma once
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>
#include "../BaseView.hpp"


// Forward declarations
class SetupPage;
class MonocularPage;
class MultiCameraPage;


/**
 * @brief Top-level frame managing the step-by-step calibration user interface.
 *
 * This class orchestrate a tabbed multi-page workflow interface and governs
 * navigation and acts as the parent container for individual steps:
 * Setup, Detection, and Calibration.
 */
class CalibrationWorkflowView : public BaseView, public MarkedNotebook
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
    CalibrationWorkflowView(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationWorkflowView() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the Setup workflow step panel. */
    SetupPage* GetSetupPage() const;

    /** @brief Returns a pointer to the Monocular workflow step panel. */
    MonocularPage* GetMonocularPage() const;

    /** @brief Returns a pointer to the Multi-camera workflow step panel. */
    MultiCameraPage* GetMultiCameraPage() const;

private:
    void BuildUI();

private:
	SetupPage* m_setupPage;

    MonocularPage* m_monocularPage;

    MultiCameraPage* m_multiCameraPage;
};
