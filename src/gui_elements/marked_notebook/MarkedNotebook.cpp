#include "MarkedNotebook.hpp"
#include <wx/notebook.h>
#include <wx/sizer.h>
#include <wx/aui/auibook.h>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>


static const wxString DISABLED_SUFFIX{ wxT(" (disabled)") };

///////////////////////////////

MarkedNotebook::MarkedNotebook(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
    : wxPanel(parent, winid, pos, size, style, name)
{
    m_notebook = new wxNotebook(this, wxID_ANY);

    wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);
    sizer->Add(m_notebook, 1, wxEXPAND | wxALL, 0);
    SetSizer(sizer);

    m_pixelTooltip = new PersistentToolTip(this, wxEmptyString, true);

    m_notebook->Bind(wxEVT_MOTION, &MarkedNotebook::OnMouseMove, this);
    m_notebook->Bind(wxEVT_LEAVE_WINDOW, &MarkedNotebook::OnLeaveNotebook, this);
    m_notebook->Bind(wxEVT_LEFT_DOWN, &MarkedNotebook::OnPageChanging, this);
    m_notebook->Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, &MarkedNotebook::OnPageChanged, this);
}

///////////////////////////////

int MarkedNotebook::GoToPage(wxWindow* page)
{
    if (m_disabledPages.contains(m_notebook->FindPage(page)))
    {
        // If the page is disabled, do not allow navigation to it
        return wxNOT_FOUND;
    }

	return m_notebook->SetSelection(m_notebook->FindPage(page));
}

void MarkedNotebook::EnablePage(wxWindow* page)
{
    int pageIndex = m_notebook->FindPage(page);
    if (pageIndex == wxNOT_FOUND)
        return;

    page->Enable();

    wxString txt = m_notebook->GetPageText(pageIndex);
    txt.Replace(DISABLED_SUFFIX, wxEmptyString, false);
    m_notebook->SetPageText(pageIndex, txt);

    m_disabledPages.erase(pageIndex);
}

void MarkedNotebook::DisablePage(
    wxWindow* page,
    const wxString& reason)
{
    if (m_disabledPages.contains(m_notebook->FindPage(page)))
        return;

    int pageIndex = m_notebook->FindPage(page);
    if (pageIndex == wxNOT_FOUND)
        return;

    page->Disable();

    wxString txt = m_notebook->GetPageText(pageIndex);
    txt.Append(DISABLED_SUFFIX);
    m_notebook->SetPageText(pageIndex, txt);

    m_disabledPages.emplace(pageIndex, reason);
}

///////////////////////////////

void MarkedNotebook::AddPage(
    wxWindow* page,
    const wxString& text,
    bool bSelect,
    int imageId)
{
    wxString t = text;
    if (bSelect)
    {
        m_currPage = m_notebook->GetPageCount();

        t = SELECTED_PAGE + text;
    }

    m_notebook->AddPage(
        page,
        t,
        bSelect,
        imageId
    );
}

void MarkedNotebook::RemoveAllPages()
{
    m_notebook->DeleteAllPages();

    m_currPage = wxNOT_FOUND;

    m_disabledPages.clear();
}

void MarkedNotebook::OnPageChanging(wxMouseEvent& event)
{
    const wxPoint pos = event.GetPosition();

    // Determine which notebook tab is under the mouse.
    const int page = m_notebook->HitTest(pos);

    if (m_disabledPages.contains(page))
    {
        // Don't let wxNotebook process the click.
        return;
    }

    event.Skip();
}

void MarkedNotebook::OnPageChanged(wxBookCtrlEvent& event)
{
    if (m_currPage != wxNOT_FOUND)
    {
        wxString txt = m_notebook->GetPageText(m_currPage);
        txt.Replace(SELECTED_PAGE, wxEmptyString, false);
        m_notebook->SetPageText(m_currPage, txt);
    }

    m_currPage = event.GetSelection();

    wxString txt = m_notebook->GetPageText(m_currPage);
    txt.Prepend(SELECTED_PAGE);
    m_notebook->SetPageText(m_currPage, txt);
}

void MarkedNotebook::OnMouseMove(wxMouseEvent& event)
{
    const wxPoint pos = event.GetPosition();

    const int page = m_notebook->HitTest(pos);

    if (m_disabledPages.contains(page))
    {
        if (!m_pixelTooltip->IsShown())
        {
            m_pixelTooltip->ShowAt(
                ClientToScreen(ScreenToClient(wxGetMousePosition())),
                m_disabledPages.at(page)
            );
        }
    }
    else
    {
        m_pixelTooltip->DismissNow();
    }

    event.Skip();
}

void MarkedNotebook::OnLeaveNotebook(wxMouseEvent& event)
{
    m_pixelTooltip->DismissNow();

    event.Skip();
}
