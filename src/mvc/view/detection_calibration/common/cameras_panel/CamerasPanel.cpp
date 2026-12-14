#include "CamerasPanel.hpp"
#include <wx/stattext.h>
#include <wx/choice.h>
#include <wx/tglbtn.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/checkbox.h>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/DummyRenderingPanel.hpp>
#include "CamerasPanelEvents.hpp"


CamerasPanel::CamerasPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: wxPanel(parent, winid, pos, size, style, name)
{
	BuildUI();

    RefreshDisplay();
}

///////////////////////////

void CamerasPanel::UseImageDisplay(const std::optional<wxString>& displayId)
{
    if (displayId.has_value())
        m_imageDisplayToUse = displayId.value();

    if (m_useImageDisplay)
    {
        if (displayId.has_value())
            RefreshDisplay();

        return;
    }

    m_useImageDisplay = true;

    m_renderingPanel->Hide();

    m_imagesPanelScrolled->Show();

    RefreshDisplay();
}

void CamerasPanel::ImageDisplayToUse(const wxString& displayId)
{
    m_imageDisplayToUse = displayId;
}

void CamerasPanel::UseAuxiliaryPanel()
{
    if (!m_useImageDisplay)
        return;

    m_useImageDisplay = false;

    m_renderingPanel->Show();

    m_imagesPanelScrolled->Hide();

    Layout();
}

ImagePanel* CamerasPanel::GetImageDisplay(const wxString& displayId) const
{
    if (!m_imagePanels.contains(displayId))
        return nullptr;

    return m_imagePanels.at(displayId);
}

void CamerasPanel::SetAuxiliaryPanel(RenderingPanel* panel)
{
    if (!panel)
        return;

    panel->Show(!m_useImageDisplay);

    if (m_renderingPanel)
    {
        m_displaySizer->Detach(m_renderingPanel);

        m_renderingPanel->Destroy();
    }

    m_renderingPanel = panel;

    m_displaySizer->Add(m_renderingPanel, 1, wxEXPAND | wxALL, 0);

    Layout();
}

RenderingPanel* CamerasPanel::GetAuxiliaryPanel() const
{
    return m_renderingPanel;
}

void CamerasPanel::RefreshDisplay()
{
    if (m_renderingPanel->IsShown())
        return;

    // Remove everything from the sizer first, without destroying the windows
    m_imagesPanelScrolledSizer->Clear(false);

    if (!IsShowAll())
    {
        m_imagesPanelScrolledSizer->SetCols(1);
        for (const auto& [id, panel] : m_imagePanels)
        {
            const bool visible = (id == m_imageDisplayToUse);

            if (visible)
                m_imagesPanelScrolledSizer->Add(panel, 1, wxEXPAND | wxALL, 0);

            panel->Show(visible);
        }
    }
    else
    {
        for (const auto& [_, panel] : m_imagePanels)
        {
            m_imagesPanelScrolledSizer->Add(panel, 1, wxEXPAND | wxALL, 0);

            panel->Show(true);
        }

        if (m_imagePanels.size() < 3)
        {
            m_imagesPanelScrolledSizer->SetCols(1);
        }
        else if (m_imagePanels.size() >= 3)
        {
            m_imagesPanelScrolledSizer->SetCols(2);
        }
    }

    m_imagesPanelScrolledSizer->Layout();
    m_imagesPanelScrolled->Layout();
    m_imagesPanelScrolled->FitInside();
}

void CamerasPanel::UnselectCamera()
{
    m_devicesList->SetSelection(wxNOT_FOUND);
}

void CamerasPanel::SelectCamera(const wxString& camera)
{
    m_devicesList->SetStringSelection(camera);
}

wxString CamerasPanel::GetSelectedCamera() const
{
    if (!m_devicesList)
        return wxEmptyString;

    return m_devicesList->GetStringSelection();
}

std::vector<wxString> CamerasPanel::GetCameras() const
{
    wxArrayString tmp = m_devicesList->GetStrings();

    std::vector<wxString> camerasIds;
    camerasIds.reserve(tmp.size());

    for (auto& t : tmp) camerasIds.push_back(std::move(t));

    return camerasIds;
}

bool CamerasPanel::IsCameraSelected() const
{
    return m_devicesList->GetStringSelection() != wxEmptyString;
}

void CamerasPanel::AddCamera(const wxString& cameraId)
{
    m_devicesList->Append(cameraId);
}

void CamerasPanel::SetCameras(const std::vector<wxString> &cameraIds)
{
    RemoveAllCameras();

    for (const auto& cameraId : cameraIds)
    {
        AddCamera(cameraId);
    }
}

void CamerasPanel::RemoveCamera(const wxString& cameraId)
{
    int index = m_devicesList->FindString(cameraId);
    if (index != wxNOT_FOUND)
    {
        m_devicesList->Delete(index);
    }

    if (IsCameraSelected())
        PersistentToolTip::SetToolTip(m_devicesList, GetSelectedCamera());
    else
        PersistentToolTip::RemoveToolTip(m_devicesList);
}

void CamerasPanel::RemoveAllCameras()
{
    m_devicesList->Clear();

    PersistentToolTip::RemoveToolTip(m_devicesList);
}

void CamerasPanel::ShowDevicesList(bool show)
{
    m_deviceLabel->Show(show);
    m_devicesList->Show(show);

    Layout();
}

void CamerasPanel::EnableDevicesList(bool enable)
{
    m_enableDevicesList = enable;

    m_devicesList->Enable(m_enableDevicesList && !m_showAllCamerasBtn->GetValue());
}

void CamerasPanel::ShowAll(bool show)
{
    m_showAllCamerasBtn->SetValue(show);

    m_devicesList->Enable(m_enableDevicesList && !m_showAllCamerasBtn->GetValue());

    RefreshDisplay();
}

void CamerasPanel::UseShowAll(bool use)
{
    m_useShowAll = use;

    m_showAllCamerasBtn->Show(m_useShowAll && m_imagePanels.size() > 1);
}

bool CamerasPanel::IsShowAll() const
{
    return m_showAllCamerasBtn->GetValue();
}

void CamerasPanel::AddImageDisplay(const wxString& displayId)
{
    if (m_imagePanels.contains(displayId))
        return;

    // Image panel
    ImagePanel* imagePanel = new ImagePanel(m_imagesPanelScrolled, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE, displayId);
    imagePanel->SetBackgroundColour(*wxWHITE);
    imagePanel->SetMinSize(FromDIP(wxSize(300, 300)));
    imagePanel->SetDisplayMode(ImagePanel::FIT_ASPECT_RATIO);

    m_imagePanels[displayId] = imagePanel;

    m_showAllCamerasBtn->Show(m_useShowAll && m_imagePanels.size() > 1);

    RefreshDisplay();
}

void CamerasPanel::RemoveImageDisplay(const wxString& displayId)
{
    if (!m_imagePanels.contains(displayId))
        return;

    ImagePanel* imagePanel = m_imagePanels.at(displayId);

    m_imagesPanelScrolledSizer->Detach(imagePanel);

    imagePanel->Destroy();

    m_imagePanels.erase(displayId);

    m_showAllCamerasBtn->Show(m_useShowAll && m_imagePanels.size() > 1);

    RefreshDisplay();
}

void CamerasPanel::RemoveAllImageDisplay()
{
    while (!m_imagePanels.empty())
    {
        RemoveImageDisplay(m_imagePanels.begin()->first);
    }

    m_showAllCamerasBtn->Hide();
}

void CamerasPanel::ClearAllImageDisplay()
{
    for (const auto& [_, p] : m_imagePanels) p->ClearDisplay();
}

void CamerasPanel::DrawBoard(bool draw)
{
    m_drawBoard->SetValue(draw);
}

bool CamerasPanel::IsDrawBoardEnabled() const
{
    return m_drawBoard->GetValue();
}

void CamerasPanel::DrawMarks(bool draw)
{
    m_drawMarks->SetValue(draw);
}

bool CamerasPanel::IsDrawMarksEnabled() const
{
    return m_drawMarks->GetValue();
}

void CamerasPanel::DrawWCS(bool draw)
{
    m_drawWCS->SetValue(draw);
}

bool CamerasPanel::IsDrawWCSEnabled() const
{
    return m_drawWCS->GetValue();
}

///////////////////////////

void CamerasPanel::BuildUI()
{
    wxStaticBoxSizer* imagePanelBox = new wxStaticBoxSizer(wxVERTICAL, this, "Image Display");

    // Device selection
    wxBoxSizer* deviceSizer = new wxBoxSizer(wxHORIZONTAL);

    m_deviceLabel = new wxStaticText(this, wxID_ANY, "Camera:");

    m_devicesList = new wxChoice(this, wxID_ANY);
    m_devicesList->Bind(wxEVT_CHOICE, &CamerasPanel::OnChangeCamera, this);
    m_devicesList->SetMaxSize(FromDIP(wxSize(400, -1)));

    m_showAllCamerasBtn = new wxToggleButton(this, wxID_ANY, "Show all");
    m_showAllCamerasBtn->Hide();
    m_showAllCamerasBtn->Bind(wxEVT_TOGGLEBUTTON, &CamerasPanel::OnShowAllCameras, this);

    deviceSizer->Add(m_deviceLabel, 0, wxALIGN_CENTER_VERTICAL, 0);
    deviceSizer->Add(m_devicesList, 1, wxALIGN_CENTER_VERTICAL, 0);
    deviceSizer->Add(m_showAllCamerasBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, 0);

    imagePanelBox->Add(deviceSizer, 0, wxEXPAND | wxALL, 0);


    // Display section
    m_displaySizer = new wxBoxSizer(wxVERTICAL);

    // Image scrolled
    m_imagesPanelScrolledSizer = new wxGridSizer(1, 0, 0);

    m_imagesPanelScrolled = new wxScrolledWindow(this, wxID_ANY);
    m_imagesPanelScrolled->SetScrollRate(10, 10);

    m_imagesPanelScrolled->SetSizer(m_imagesPanelScrolledSizer);

    m_displaySizer->Add(m_imagesPanelScrolled, 1, wxEXPAND | wxALL, 0);

    m_renderingPanel = new DummyRenderingPanel(this);
    m_renderingPanel->Hide();

    m_displaySizer->Add(m_renderingPanel, 1, wxEXPAND | wxALL, 0);

    imagePanelBox->Add(m_displaySizer, 1, wxEXPAND | wxALL, 0);

    // Draw options
    m_drawOptionsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_drawBoard = new wxCheckBox(this, wxID_ANY, "Draw board");
    m_drawBoard->Bind(wxEVT_CHECKBOX, &CamerasPanel::OnDrawOptionChanged, this);

    m_drawMarks = new wxCheckBox(this, wxID_ANY, "Draw marks");
    m_drawMarks->Bind(wxEVT_CHECKBOX, &CamerasPanel::OnDrawOptionChanged, this);

    m_drawWCS = new wxCheckBox(this, wxID_ANY, "Draw WCS");
    m_drawWCS->Bind(wxEVT_CHECKBOX, &CamerasPanel::OnDrawOptionChanged, this);

    m_drawOptionsSizer->Add(m_drawBoard, 0, wxALIGN_CENTER_VERTICAL, 0);
    m_drawOptionsSizer->Add(m_drawMarks, 0, wxALIGN_CENTER_VERTICAL, 0);
    m_drawOptionsSizer->Add(m_drawWCS, 0, wxALIGN_CENTER_VERTICAL, 0);

    imagePanelBox->Add(m_drawOptionsSizer, 0, wxEXPAND | wxALL, 0);

    SetSizer(imagePanelBox);
}

void CamerasPanel::OnDrawOptionChanged(wxCommandEvent& event)
{
    // Let the parent know that a draw option changed
    wxCommandEvent evt(GUI_DRAW_OPTION_CHANGED, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void CamerasPanel::OnChangeCamera(wxCommandEvent& event)
{
    if (IsCameraSelected())
        PersistentToolTip::SetToolTip(m_devicesList, GetSelectedCamera());
    else
        PersistentToolTip::RemoveToolTip(m_devicesList);

    wxCommandEvent evt(GUI_CAMERA_CHANGED, GetId());

    ProcessEvent(evt);
}

void CamerasPanel::OnShowAllCameras(wxCommandEvent& event)
{
    m_devicesList->Enable(m_enableDevicesList && !m_showAllCamerasBtn->GetValue());

    RefreshDisplay();

    wxCommandEvent evt(GUI_SHOW_ALL_DISPLAY, GetId());
    evt.SetInt(m_showAllCamerasBtn->GetValue());

    ProcessEvent(evt);

    event.Skip();
}
