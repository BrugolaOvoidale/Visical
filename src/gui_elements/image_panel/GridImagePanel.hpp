#pragma once
#include <wx/panel.h>
#include <wx/string.h>


// Forward declarations
class ImagePanel;
class wxScrolledWindow;
class wxGridSizer;


/**
 * @brief wxWidgets panel that arranges image panels in a scrollable grid.
 *
 * Manages named ImagePanel instances inside a scrolled window with a grid
 * sizer and provides methods to add, remove, retrieve, and refresh them.
 */
class GridImagePanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    GridImagePanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~GridImagePanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Retrieves the image panel associated with the given ID.
     * @param displayId Identifier of the target image display.
     * @return Pointer to the matching ImagePanel, or nullptr if not found.
     */
    ImagePanel* GetImageDisplay(const wxString& displayId) const;

    /** @brief Returns a copy of all image panels mapped by display ID. */
    std::unordered_map<wxString, ImagePanel*> GetAllImageDisplays() const;

    /** @brief Updates the grid layout and redraws the panel. */
    void RefreshDisplay();

    /**
     * @brief Adds a new image panel paired with the specified ID.
     * @param displayId Identifier for the new image display.
     */
    void AddImageDisplay(const wxString& displayId);

    /** @brief Remove an ImageDisplay. */
    void RemoveImageDisplay(const wxString& displayId);

    /** @brief Remove all ImageDisplay. */
    void RemoveAllImageDisplay();

private:
    void BuildUI();

private:
    wxScrolledWindow* m_imagesPanelScrolled;

    wxGridSizer* m_imagesPanelScrolledSizer;

    std::unordered_map<wxString, ImagePanel*> m_imagePanels;
};