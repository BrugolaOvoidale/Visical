#include "MultiCameraPage.hpp"
#include <wx/notebook.h>
#include "../monocular/detection/DetectionPage.hpp"
#include "rig_overview/RigOverview.hpp"
#include "calibration/MultiCameraCalibrationPage.hpp"


MultiCameraPage::MultiCameraPage(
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

/////////////////////////////

RigOverview* MultiCameraPage::GetRigOverview() const
{
    return m_rigOverview;
}

DetectionPage *MultiCameraPage::GetDetectionPage() const
{
	return m_detectionPage;
}

MultiCameraCalibrationPage* MultiCameraPage::GetCalibrationPage() const
{
	return m_calibrationPage;
}

/////////////////////////////

void MultiCameraPage::BuildUI()
{
	m_rigOverview = new RigOverview(m_notebook);

	m_detectionPage = new DetectionPage(m_notebook);

	m_calibrationPage = new MultiCameraCalibrationPage(m_notebook);

	AddPage(m_rigOverview, "Rig Overview", true);

	AddPage(m_detectionPage, "Detection");

	AddPage(m_calibrationPage, "Calibration");
}