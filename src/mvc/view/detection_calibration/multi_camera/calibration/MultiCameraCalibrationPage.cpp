#include "MultiCameraCalibrationPage.hpp"
#include <wx/notebook.h>
#include <mvc/view/detection_calibration/monocular/calibration/setup/CalibrationSetup.hpp>
#include "operation/MultiCameraCalibrationOperation.hpp"


MultiCameraCalibrationPage::MultiCameraCalibrationPage(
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

CalibrationSetup* MultiCameraCalibrationPage::GetCalibrationSetup() const
{
    return m_setupPage;
}

MultiCameraCalibrationOperation* MultiCameraCalibrationPage::GetCalibrationOperation() const
{
    return m_operationPage;
}

//////////////////////////////////////////////////////////////////////////////////////

void MultiCameraCalibrationPage::BuildUI()
{
    m_setupPage = new CalibrationSetup(m_notebook);

    m_operationPage = new MultiCameraCalibrationOperation(m_notebook);

    AddPage(m_setupPage, "Setup", true);

    AddPage(m_operationPage, "Operation");
}