#include "CalibrationCamerasPanel.hpp"
#include <wx/tglbtn.h>
#include <wx/sizer.h>
#include "CalibrationCamerasPanelEvents.hpp"



CalibrationCamerasPanel::CalibrationCamerasPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: CamerasPanel(parent, winid, pos, size, style, name)
{
	BuildUI();
}

/////////////////////////////////////////////////

void CalibrationCamerasPanel::CheckUndistort(bool check)
{
	m_undistortBtn->SetValue(check);
}

bool CalibrationCamerasPanel::IsUndistortChecked() const
{
	return m_undistortBtn->GetValue();
}

/////////////////////////////////////////////////

void CalibrationCamerasPanel::BuildUI()
{
	m_undistortBtn = new wxToggleButton(this, wxID_ANY, "Undistort");
	m_undistortBtn->Bind(wxEVT_TOGGLEBUTTON, &CalibrationCamerasPanel::OnUndistort, this);

	m_drawOptionsSizer->Add(m_undistortBtn, 0, wxALIGN_CENTER_VERTICAL, 0);

	ShowDevicesList(false);
}

void CalibrationCamerasPanel::OnUndistort(wxCommandEvent& event)
{
    // Let the parent know
	wxCommandEvent evt(GUI_UNDISTORT, GetId());
	evt.SetInt(m_undistortBtn->GetValue());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}