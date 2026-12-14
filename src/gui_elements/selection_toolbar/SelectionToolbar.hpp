#pragma once
#include <wx/panel.h>


// Forward declarations
class wxButton;
class wxStaticText;
class wxCommandEvent;


/**
 * @brief Simple panel with a list of actions.
 */
class SelectionToolbar : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    SelectionToolbar(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~SelectionToolbar() = default;

protected:
    virtual void OnButtonImpl() = 0;

    void OnAction(wxCommandEvent& event);

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnButton(wxCommandEvent&);

protected:
    wxButton* m_button;
};