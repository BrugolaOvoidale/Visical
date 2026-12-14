#include "RigOverview.hpp"
#include <wx/sizer.h>
#include <wx/scrolwin.h>
#include <calibration/calibrator/CalibratedCamera.hpp>
#include "camera_calibration_card/CameraCalibrationCard.hpp"


RigOverview::RigOverview(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this),
    wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

/////////////////////////

void RigOverview::SetCameras(const std::vector<wxString>& camerasIds)
{
    Freeze();

    RemoveAllCameras();

    for (const auto& id : camerasIds)
    {
        AddCamera(id);
    }

    Thaw();
}

void RigOverview::AddCamera(const wxString& cameraId)
{
    if (m_rig.contains(cameraId))
        return;

    CameraCalibrationCard* card = new CameraCalibrationCard(m_rigScrolled, cameraId);
    card->SetMinSize(FromDIP(card->GetBestSize()));
    card->SetMaxSize(FromDIP(card->GetBestSize()));

    m_rigSizer->Add(card, 0, wxEXPAND | wxALL, 10);

    m_rig.emplace(cameraId, card);

    Layout();
}

void RigOverview::RemoveCamera(const wxString& cameraId)
{
    if (!m_rig.contains(cameraId))
        return;

    CameraCalibrationCard* card = m_rig.at(cameraId);

    m_rigSizer->Detach(card);

    card->Destroy();

    m_rig.erase(cameraId);

    Layout();
}

void RigOverview::RemoveAllCameras()
{
    m_rig.clear();

    m_rigSizer->Clear(true);

    Layout();
}

CameraCalibrationCard* RigOverview::GetCard(const wxString& cameraId)
{
    if (!m_rig.contains(cameraId))
        return nullptr;

    return m_rig.at(cameraId);
}

std::vector<wxString> RigOverview::GetCamerasIds() const
{
    std::vector<wxString> cameras;
    cameras.reserve(m_rig.size());

    for (const auto& [camId, _] : m_rig) cameras.push_back(camId);

    return cameras;
}

/////////////////////////

void RigOverview::BuildUI()
{
    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);

    // Rig Box
    m_rigBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Rig");

    m_rigSizer = new wxFlexGridSizer(2, 0, 0);
	m_rigSizer->AddGrowableCol(0, 0);
	m_rigSizer->AddGrowableCol(1, 0);

    m_rigScrolled = new wxScrolledWindow(this, wxID_ANY);
    m_rigScrolled->SetScrollRate(10, 10);

    m_rigScrolled->SetSizer(m_rigSizer);

    m_rigBox->Add(m_rigScrolled, 1, wxEXPAND | wxALL, 0);

    vbox->Add(m_rigBox, 1, wxEXPAND | wxALL, 0);

    // Set the sizer
    SetSizer(vbox);
}
