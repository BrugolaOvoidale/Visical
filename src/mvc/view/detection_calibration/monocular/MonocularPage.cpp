#include "MonocularPage.hpp"
#include <wx/notebook.h>
#include "detection/DetectionPage.hpp"
#include "calibration/CalibrationPage.hpp"


MonocularPage::MonocularPage(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: MarkedNotebook(parent, winid, pos, size, style, name)
{
	BuildUI();
}

/////////////////////////////

DetectionPage* MonocularPage::GetDetectionPage() const
{
	return m_detectionPage;
}

CalibrationPage* MonocularPage::GetCalibrationPage() const
{
	return m_calibrationPage;
}

/////////////////////////////

void MonocularPage::BuildUI()
{
	m_detectionPage = new DetectionPage(m_notebook);

	m_calibrationPage = new CalibrationPage(m_notebook);

	AddPage(m_detectionPage, "Detection", true);

	AddPage(m_calibrationPage, "Calibration");
}