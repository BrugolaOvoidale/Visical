#include "CalibrationDatasetActions.hpp"
#include <wx/stattext.h>
#include <wx/menu.h>
#include <wx/button.h>


CalibrationDatasetActions::CalibrationDatasetActions(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : SelectionToolbar(parent, winid, pos, size, style, name)
{
}

/////////////////////////////////////////////////////

void CalibrationDatasetActions::SetCounts(
    int total,
    int problematic,
    int included)
{
    m_total = total;

    m_problematic = problematic;

    m_included = included;

    Layout();
}

/////////////////////////////////////////////////////

void CalibrationDatasetActions::OnButtonImpl()
{
    wxMenu menu;
    menu.Append(Action::INCLUDE_ALL, "Include all");
    menu.Append(Action::EXCLUDE_ALL, "Exclude all");

    menu.AppendSeparator();

    wxMenuItem* incProb = menu.Append(
        Action::INCLUDE_PROBLEMATIC,
        wxString::Format("Include problematic (%d)", m_problematic)
    );
    wxMenuItem* excProb = menu.Append(
        Action::EXCLUDE_PROBLEMATIC,
        wxString::Format("Exclude problematic (%d)", m_problematic)
    );

    menu.AppendSeparator();

    menu.Append(Action::INVERT, "Invert selection");

    // Disable the problematic actions when there is nothing to act on
    incProb->Enable(m_problematic > 0);
    excProb->Enable(m_problematic > 0);

    menu.Bind(wxEVT_MENU, &CalibrationDatasetActions::OnAction, this);

    // Pop the menu up just below the button
    wxPoint pos = m_button->GetPosition();
    PopupMenu(&menu, pos.x, pos.y + m_button->GetSize().GetHeight());
}