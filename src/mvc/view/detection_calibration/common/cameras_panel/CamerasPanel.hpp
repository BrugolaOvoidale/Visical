#pragma once
#include <wx/panel.h>


// Forward declarations
class wxBoxSizer;
class wxStaticText;
class wxChoice;
class wxToggleButton;
class wxScrolledWindow;
class wxGridSizer;
class wxCheckBox;
class ImagePanel;
class RenderingPanel;


/**
 * @brief wxWidgets panel for selecting cameras, toggling overlay options, and
 * displaying camera image panels or an auxiliary rendering panel.
 */
class CamerasPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs the cameras panel and initializes its UI layout.
     * @param parent Parent window.
     * @param winid Window identifier.
     * @param pos Window position.
     * @param size Window size.
     * @param style Window style flags.
     * @param name Window name.
     */
    CamerasPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CamerasPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Enables or disables image display mode and optionally selects a display.
     * @param displayId Optional identifier of the image display to activate.
     */
    void UseImageDisplay(const std::optional<wxString>& displayId = std::nullopt);

    /**
     * @brief Sets the target image display identifier to use.
     * @param displayId Identifier of the image display.
     */
    void ImageDisplayToUse(const wxString& displayId);

    /** @brief Switches the display area to use the auxiliary rendering panel. */
    void UseAuxiliaryPanel();

    /**
     * @brief Returns the image panel associated with the given display ID.
     * @param displayId Identifier of the image display.
     * @return Pointer to the matching ImagePanel, or nullptr if not found.
     */
    ImagePanel* GetImageDisplay(const wxString& displayId) const;

    /**
     * @brief Sets the auxiliary rendering panel.
     * @param panel Pointer to the rendering panel to use.
     */
    void SetAuxiliaryPanel(RenderingPanel* panel);

    /** @brief Returns the auxiliary rendering panel. */
    RenderingPanel* GetAuxiliaryPanel() const;

    /** @brief Refreshes the active display layout and view. */
    void RefreshDisplay();

    /** @brief Clears the active camera selection. */
    void UnselectCamera();

    /**
     * @brief Selects the specified camera in the device list.
     * @param cameraId Identifier of the camera to select.
     */
    void SelectCamera(const wxString& cameraId);

    /** @brief Returns the identifier of the currently selected camera. */
    wxString GetSelectedCamera() const;

    /** @brief Returns the list of registered camera identifiers. */
    std::vector<wxString> GetCameras() const;

    /** @brief Returns true if a camera is currently selected. */
    bool IsCameraSelected() const;

    /**
     * @brief Adds a camera identifier to the panel.
     * @param cameraId Identifier of the camera to add.
     */
    void AddCamera(const wxString& cameraId);

    /**
     * @brief Replaces the list of available cameras.
     * @param cameraIds List of camera identifiers to set.
     */
    void SetCameras(const std::vector<wxString>& cameraIds);

    /**
     * @brief Removes a camera from the panel.
     * @param cameraId Identifier of the camera to remove.
     */
    void RemoveCamera(const wxString& cameraId);

    /** @brief Removes all cameras from the device list. */
    void RemoveAllCameras();

    /**
     * @brief Shows or hides the camera selection controls.
     * @param show True to show the controls, false to hide them.
     */
    void ShowDevicesList(bool show = true);

    /**
     * @brief Enables or disables the camera selection control.
     * @param enable True to enable selection, false to disable it.
     */
    void EnableDevicesList(bool enable = true);

    /**
     * @brief Shows or hides the "Show All" toggle control.
     * @param show True to show the control, false to hide it.
     */
    void ShowAll(bool show = true);

    /**
     * @brief Enables or disables "Show All" mode.
     * @param use True to enable "Show All" mode, false otherwise.
     */
    void UseShowAll(bool use = true);

    /** @brief Returns true if "Show All" mode is currently active. */
    bool IsShowAll() const;

    /**
     * @brief Adds a new image display panel associated with an ID.
     * @param displayId Identifier for the new image display.
     */
    void AddImageDisplay(const wxString& displayId);

    /**
     * @brief Removes the image display associated with the given ID.
     * @param displayId Identifier of the image display to remove.
     */
    void RemoveImageDisplay(const wxString& displayId);

    /** @brief Removes all image display panels. */
    void RemoveAllImageDisplay();

    /** @brief Clears the contents of all image display panels. */
    void ClearAllImageDisplay();

    /**
     * @brief Enables or disables drawing the calibration board overlay.
     * @param draw True to draw the board overlay, false to hide it.
     */
    void DrawBoard(bool draw);

    /** @brief Returns true if drawing the calibration board overlay is enabled. */
    bool IsDrawBoardEnabled() const;

    /**
     * @brief Enables or disables drawing detected feature marks overlay.
     * @param draw True to draw feature marks, false to hide them.
     */
    void DrawMarks(bool draw);

    /** @brief Returns true if drawing detected feature marks is enabled. */
    bool IsDrawMarksEnabled() const;

    /**
     * @brief Enables or disables drawing World Coordinate System (WCS) axes.
     * @param draw True to draw WCS axes, false to hide them.
     */
    void DrawWCS(bool draw);

    /** @brief Returns true if drawing World Coordinate System (WCS) axes is enabled. */
    bool IsDrawWCSEnabled() const;

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnDrawOptionChanged(wxCommandEvent& event);

    void OnChangeCamera(wxCommandEvent& event);

    void OnShowAllCameras(wxCommandEvent& event);

protected:
    wxBoxSizer* m_drawOptionsSizer;

private:
    wxStaticText* m_deviceLabel;

    wxChoice* m_devicesList;

    wxToggleButton* m_showAllCamerasBtn;

    wxBoxSizer* m_displaySizer;

    wxScrolledWindow* m_imagesPanelScrolled;

    wxGridSizer* m_imagesPanelScrolledSizer;

    std::unordered_map<wxString, ImagePanel*> m_imagePanels;

    RenderingPanel* m_renderingPanel;

    wxCheckBox* m_drawBoard;

    wxCheckBox* m_drawMarks;

    wxCheckBox* m_drawWCS;

    bool m_enableDevicesList{ true };

    bool m_useShowAll{ true };

    bool m_useImageDisplay{ true };

    wxString m_imageDisplayToUse;
};