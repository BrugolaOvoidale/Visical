#include "GridImagePanel.hpp"
#include <wx/sizer.h>
#include <wx/scrolwin.h>
#include "ImagePanel.hpp"


GridImagePanel::GridImagePanel(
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

///////////////////////////////

ImagePanel* GridImagePanel::GetImageDisplay(const wxString& displayId) const
{
    if (!m_imagePanels.contains(displayId))
        return nullptr;

    return m_imagePanels.at(displayId);
}

std::unordered_map<wxString, ImagePanel*> GridImagePanel::GetAllImageDisplays() const
{
    return m_imagePanels;
}

void GridImagePanel::RefreshDisplay()
{
    // Remove everything from the sizer first, without destroying the windows
    m_imagesPanelScrolledSizer->Clear(false);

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

    m_imagesPanelScrolledSizer->Layout();
    m_imagesPanelScrolled->Layout();
    m_imagesPanelScrolled->FitInside();
}

void GridImagePanel::AddImageDisplay(const wxString& displayId)
{
    if (m_imagePanels.contains(displayId))
        return;

    // Image panel
    ImagePanel* imagePanel = new ImagePanel(m_imagesPanelScrolled, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE, displayId);
    imagePanel->SetBackgroundColour(*wxWHITE);
    imagePanel->SetMinSize(FromDIP(wxSize(300, 300)));
    imagePanel->SetDisplayMode(ImagePanel::FIT_ASPECT_RATIO);

    m_imagePanels[displayId] = imagePanel;

    RefreshDisplay();
}

void GridImagePanel::RemoveImageDisplay(const wxString& displayId)
{
    if (!m_imagePanels.contains(displayId))
        return;

    ImagePanel* imagePanel = m_imagePanels.at(displayId);

    m_imagesPanelScrolledSizer->Detach(imagePanel);

    imagePanel->Destroy();

    m_imagePanels.erase(displayId);

    RefreshDisplay();
}

void GridImagePanel::RemoveAllImageDisplay()
{
    while (!m_imagePanels.empty())
    {
        RemoveImageDisplay(m_imagePanels.begin()->first);
    }
}

///////////////////////////////

void GridImagePanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    // Image scrolled
    m_imagesPanelScrolledSizer = new wxGridSizer(1, 0, 0);

    m_imagesPanelScrolled = new wxScrolledWindow(this, wxID_ANY);
    m_imagesPanelScrolled->SetScrollRate(10, 10);

    m_imagesPanelScrolled->SetSizer(m_imagesPanelScrolledSizer);

    vBox->Add(m_imagesPanelScrolled, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}