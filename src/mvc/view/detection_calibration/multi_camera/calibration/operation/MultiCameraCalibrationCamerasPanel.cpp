#include "MultiCameraCalibrationCamerasPanel.hpp"
#include <wx/tglbtn.h>
#include <wx/sizer.h>
#include "MultiCameraCalibrationCamerasPanelEvents.hpp"



MultiCameraCalibrationCamerasPanel::MultiCameraCalibrationCamerasPanel(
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

void MultiCameraCalibrationCamerasPanel::Check3DRig(bool check)
{
	m_3DRigBtn->SetValue(check);
}

bool MultiCameraCalibrationCamerasPanel::Is3DRigChecked() const
{
	return m_3DRigBtn->GetValue();
}

/////////////////////////////////////////////////

void MultiCameraCalibrationCamerasPanel::BuildUI()
{
	m_3DRigBtn = new wxToggleButton(this, wxID_ANY, "3D rig");
	m_3DRigBtn->Bind(wxEVT_TOGGLEBUTTON, &MultiCameraCalibrationCamerasPanel::On3DRig, this);

	m_drawOptionsSizer->Add(m_3DRigBtn, 0, wxALIGN_CENTER_VERTICAL, 0);

	ShowDevicesList(false);
	UseShowAll(false);
}

void MultiCameraCalibrationCamerasPanel::On3DRig(wxCommandEvent& event)
{
    // Let the parent know
	wxCommandEvent evt(GUI_3D_RIG, GetId());
	evt.SetInt(m_3DRigBtn->GetValue());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}