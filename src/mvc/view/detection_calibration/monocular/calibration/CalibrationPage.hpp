#pragma once
#include <mvc/view/BaseView.hpp>
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>


// Forward declarations
class CalibrationSetup;
class CalibrationOperation;


/**
 * @brief View responsible for managing the actual calibration step.
 */
class CalibrationPage : public BaseView, public MarkedNotebook
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationPage(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationPage() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns a pointer to the Setup workflow step panel. */
    CalibrationSetup* GetCalibrationSetup() const;

    /** @brief Returns a pointer to the Operation workflow step panel. */
    CalibrationOperation* GetCalibrationOperation() const;

private:
    void BuildUI();

private:
    CalibrationSetup* m_setupPage;

    CalibrationOperation* m_operationPage;
};
