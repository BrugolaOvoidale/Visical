#include "CalibrationWorkflowView.hpp"
#include <wx/display.h>
#include <wx/notebook.h>
#include <wx/sizer.h>
#include <wx/button.h>
#include "setup/SetupPage.hpp"
#include "monocular/MonocularPage.hpp"
#include "multi_camera/MultiCameraPage.hpp"


CalibrationWorkflowView::CalibrationWorkflowView(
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

///////////////////////////////////////////////////

SetupPage* CalibrationWorkflowView::GetSetupPage() const
{
    return m_setupPage;
}

MonocularPage* CalibrationWorkflowView::GetMonocularPage() const
{
    return m_monocularPage;
}

MultiCameraPage* CalibrationWorkflowView::GetMultiCameraPage() const
{
    return m_multiCameraPage;
}

///////////////////////////////////////////////////////////////////////

void CalibrationWorkflowView::BuildUI()
{
    m_setupPage = new SetupPage(m_notebook);

    m_monocularPage = new MonocularPage(m_notebook);

    m_multiCameraPage = new MultiCameraPage(m_notebook);

    AddPage(m_setupPage, "Setup", true);

    AddPage(m_monocularPage, "Monocular");

    AddPage(m_multiCameraPage, "Multi-camera");
}
