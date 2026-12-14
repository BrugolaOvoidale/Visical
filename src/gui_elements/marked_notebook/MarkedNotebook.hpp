#pragma once
#include <wx/panel.h>
#include <wx/withimages.h>
#include <unordered_map>


// Forward declarations
class wxNotebook;
class wxBookCtrlEvent;
class PersistentToolTip;


/**
 * @brief Panel wrapping a wxNotebook with selection markers.
 */
class MarkedNotebook : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------------
    
    static inline const wxString SELECTED_PAGE{ wxT("• ") };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MarkedNotebook(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MarkedNotebook() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Programmatically changes the visible tab to the specified page panel.
     * @param page Pointer to the child window step panel.
     * @return The zero-based index of the newly active page, or 'wxNOT_FOUND' if navigation failed.
     */
    int GoToPage(wxWindow* page);

    /**
     * @brief Re-enables a previously disabled page.
     * @param page Pointer to the page window to enable.
     */
    void EnablePage(wxWindow* page);

    /**
     * @brief Disables a page and optionally records a reason for disabling it.
     * @param page Pointer to the page window to disable.
     * @param reason Optional explanation shown when interacting with the disabled page.
     */
    void DisablePage(
        wxWindow* page,
        const wxString& reason = wxEmptyString
    );

protected:
    void AddPage(
        wxWindow *page,
        const wxString& text,
        bool bSelect = false,
        int imageId = wxWithImages::NO_IMAGE
    );

    void RemoveAllPages();

private:
    void OnPageChanging(wxMouseEvent& event);

    void OnPageChanged(wxBookCtrlEvent& event);

    void OnMouseMove(wxMouseEvent& event);

    void OnLeaveNotebook(wxMouseEvent& event);

protected:
    wxNotebook* m_notebook;

    PersistentToolTip* m_pixelTooltip{ nullptr };

private:
    int m_currPage{ wxNOT_FOUND };

    std::unordered_map<int, wxString> m_disabledPages;
};