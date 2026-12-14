#include "SelectionToolbar.hpp"
#include <wx/button.h>
#include <wx/stattext.h>
#include <wx/sizer.h>
#include "SelectionToolbarMessages.hpp"


SelectionToolbar::SelectionToolbar(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : wxPanel (parent, winid, pos, size, style, name)
{
    BuildUI();
}

///////////////////////////////////

void SelectionToolbar::OnAction(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_SEL_TOOLBAR_ACTION, GetId());
    evt.SetInt(event.GetId());

    ProcessEvent(evt);

    event.Skip();
}

///////////////////////////////////

void SelectionToolbar::BuildUI()
{
    m_button = new wxButton(this, wxID_ANY, wxT("Select ▼"));

    wxBoxSizer* sizer = new wxBoxSizer(wxHORIZONTAL);
    sizer->Add(m_button, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 0);
    SetSizer(sizer);

    m_button->Bind(wxEVT_BUTTON, &SelectionToolbar::OnButton, this);
}

void SelectionToolbar::OnButton(wxCommandEvent&)
{
    OnButtonImpl();
}
