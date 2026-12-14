#include "CalibrationPage.hpp"
#include <wx/notebook.h>
#include "setup/CalibrationSetup.hpp"
#include "operation/CalibrationOperation.hpp"


CalibrationPage::CalibrationPage(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this),
    MarkedNotebook(parent, winid, pos, size, style, name)
{
    BuildUI();
}

///////////////////////////////////////////////////////////////////////

CalibrationSetup* CalibrationPage::GetCalibrationSetup() const
{
    return m_setupPage;
}

CalibrationOperation* CalibrationPage::GetCalibrationOperation() const
{
    return m_operationPage;
}

//////////////////////////////////////////////////////////////////////////////////////

void CalibrationPage::BuildUI()
{
    m_setupPage = new CalibrationSetup(m_notebook);

    m_operationPage = new CalibrationOperation(m_notebook);

    AddPage(m_setupPage, "Setup", true);

    AddPage(m_operationPage, "Operation");
}