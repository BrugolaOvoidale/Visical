#include "RigPanel.hpp"
#include <wx/sizer.h>
#include <wx/image.h>
#include <wx/bmpbuttn.h>
#include <wx/radiobut.h>
#include "RigCameraWidget.hpp"
#include "RigCameraWidgetEvents.hpp"
#include "RigCameraWidgetList.hpp"
#include "RigPanelEvents.hpp"


static const wxString PLUS_ICON{ "resources/plus.png" };
static const wxString MINUS_ICON{ "resources/minus.png" };
static const wxString SYNC_ICON{ "resources/sync.png" };
static const wxString GEAR_ICON{ "resources/gear.png" };

/////////////////////////////////////////////

RigPanel::RigPanel(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

//////////////////////////////////////////////

void RigPanel::SetRigType(RigType type)
{
    m_rigType = type;

    switch (type)
    {
        case RigType::MONOCULAR:
            MonocularMode();

            break;

        case RigType::MULTI:
            MultiCamMode();

            break;

        default:
            break;
    }

    Layout();
    GetParent()->Layout();
}

RigPanel::RigType RigPanel::GetRigType() const
{
    return m_rigType;
}

void RigPanel::AppendCamera(const wxString& cameraId)
{
    m_camOnRigList->AppendCamera(cameraId);

    Layout();
    Refresh();
    Update();
    GetParent()->Layout();
    GetParent()->Refresh();
    GetParent()->Update();
}

void RigPanel::RemoveCamera(const wxString& cameraId)
{
    m_camOnRigList->RemoveCamera(cameraId);
}

void RigPanel::SetCameras(const std::vector<wxString>& rig)
{
    m_camOnRigList->RemoveAllWidgets();

    for (const auto& c : rig) m_camOnRigList->AppendCamera(c);
}

std::vector<wxString> RigPanel::GetCameras() const
{
    const std::vector<std::shared_ptr<RigCameraWidget>> widgets = m_camOnRigList->GetAllWidgets();

    std::vector<wxString> cameras;
    cameras.reserve(widgets.size());

    for (const auto& w : widgets) cameras.push_back(w->GetCameraId());

    return cameras;
}

bool RigPanel::SetReferenceCamera(const wxString& cameraId)
{
    bool found = false;

    for (const auto& w : m_camOnRigList->GetAllWidgets())
    {
        if (w->GetCameraId() == cameraId)
        {
            w->SetReference(true);

            found = true;
        }
        else
        {
            w->SetReference(false);
        }
    }

    return found;
}

wxString RigPanel::GetReferenceCamera() const
{
    for (const auto& w : m_camOnRigList->GetAllWidgets())
    {
        if (w->IsReference())
            return w->GetCameraId();
    }

    return wxEmptyString;
}

std::optional<wxString> RigPanel::GetSelectedCamera() const
{
    return m_camOnRigList->GetSelectedCameraId();
}

//////////////////////////////////////////////

void RigPanel::BuildUI()
{
    wxBoxSizer* hBox = new wxBoxSizer(wxHORIZONTAL);


    // Rig type
    wxStaticBoxSizer* rigTypeBox = new wxStaticBoxSizer(wxVERTICAL, this, "Rig type");

    m_monocularRadio = new wxRadioButton(this, wxID_ANY, "Monocular", wxDefaultPosition, wxDefaultSize, wxRB_GROUP);
    m_monocularRadio->SetMinSize(FromDIP(wxSize(150, -1)));
    m_monocularRadio->SetMaxSize(FromDIP(wxSize(150, -1)));
    m_monocularRadio->Bind(wxEVT_RADIOBUTTON, &RigPanel::OnChangeRigType, this);

    m_multiRadio = new wxRadioButton(this, wxID_ANY, "Multi-camera");
    m_multiRadio->SetMinSize(FromDIP(wxSize(150, -1)));
    m_multiRadio->SetMaxSize(FromDIP(wxSize(150, -1)));
    m_multiRadio->Bind(wxEVT_RADIOBUTTON, &RigPanel::OnChangeRigType, this);

    rigTypeBox->AddStretchSpacer(1);
    rigTypeBox->Add(m_monocularRadio, 0, wxEXPAND | wxALL, 10);
    rigTypeBox->Add(m_multiRadio, 0, wxEXPAND | wxALL, 10);
    rigTypeBox->AddStretchSpacer(1);

    hBox->Add(rigTypeBox, 0, wxEXPAND | wxALL, 0);


    BuildRigSection();

    hBox->Add(m_rigSectionPanel, 1, wxEXPAND | wxALL, 0);

    m_rigType = RigType::MONOCULAR;
    MonocularMode();

    SetSizer(hBox);
}

void RigPanel::BuildRigSection()
{
    m_rigSectionPanel = new wxPanel(this);

    // Rig Section
    wxStaticBoxSizer* rigSection = new wxStaticBoxSizer(wxVERTICAL, m_rigSectionPanel, "Rig");

    wxBoxSizer* rigButtonSizer = new wxBoxSizer(wxHORIZONTAL);


    wxBitmap plusBitmap = wxImage(PLUS_ICON, wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_addCameraBtn = new wxBitmapButton(m_rigSectionPanel, wxID_ANY, plusBitmap);
    m_addCameraBtn->SetToolTip("Add camera to the rig");
    m_addCameraBtn->Bind(wxEVT_BUTTON, &RigPanel::OnAddRigCamera, this);

    rigButtonSizer->Add(m_addCameraBtn, 0);


    wxBitmap minusBitmap = wxImage(MINUS_ICON, wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_removeCameraBtn = new wxBitmapButton(m_rigSectionPanel, wxID_ANY, minusBitmap);
    m_removeCameraBtn->SetToolTip("Remove camera from the rig");
    m_removeCameraBtn->Bind(wxEVT_BUTTON, &RigPanel::OnRemoveRigCamera, this);

    rigButtonSizer->Add(m_removeCameraBtn, 0);


    wxBitmap syncBitmap = wxImage(SYNC_ICON, wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_syncCamerasBtn = new wxBitmapButton(m_rigSectionPanel, wxID_ANY, syncBitmap);
    m_syncCamerasBtn->SetToolTip("Synchronize rig to match the loaded cameras inside Camera Assistant");
    m_syncCamerasBtn->Bind(wxEVT_BUTTON, &RigPanel::OnSyncRig, this);

    rigButtonSizer->Add(m_syncCamerasBtn, 0);

    m_camOnRigList = new RigCameraWidgetList(m_rigSectionPanel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_camOnRigList->Bind(GUI_CAMERA_REFERENCE, &RigPanel::OnCameraReference, this);
    m_camOnRigList->SetMinSize(FromDIP(wxSize(150, 150)));

    rigSection->Add(rigButtonSizer, 0, wxALL, 0);
    rigSection->Add(m_camOnRigList, 0, wxEXPAND | wxALL, 0);

    m_rigSectionPanel->SetSizer(rigSection);
}

void RigPanel::MonocularMode()
{
    m_monocularRadio->SetValue(true);

    m_addCameraBtn->Disable();

    m_removeCameraBtn->Disable();
}

void RigPanel::MultiCamMode()
{
    m_multiRadio->SetValue(true);

    m_addCameraBtn->Enable();

    m_removeCameraBtn->Enable();
}

void RigPanel::OnChangeRigType(wxCommandEvent& event)
{
    if (m_monocularRadio->GetValue())
        SetRigType(RigType::MONOCULAR);
    else if (m_multiRadio->GetValue())
        SetRigType(RigType::MULTI);

    wxCommandEvent evt(GUI_CHANGE_RIG_TYPE, GetId());

    ProcessEvent(evt);

    event.Skip();
}

void RigPanel::OnAddRigCamera(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_ADD_CAMERA_ON_RIG, GetId());

    ProcessEvent(evt);

    event.Skip();
}

void RigPanel::OnRemoveRigCamera(wxCommandEvent& event)
{
    const std::optional<wxString> selectedCamera = m_camOnRigList->GetSelectedCameraId();
    if (selectedCamera.has_value())
    {
        wxCommandEvent evt(GUI_REMOVE_CAMERA_ON_RIG, GetId());
        evt.SetString(selectedCamera.value());

        ProcessEvent(evt);
    }
}

void RigPanel::OnSyncRig(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_SYNC_RIG, GetId());

    ProcessEvent(evt);

    event.Skip();
}

void RigPanel::OnCameraReference(wxCommandEvent& event)
{
    SetReferenceCamera(event.GetString());

    event.Skip();
}
