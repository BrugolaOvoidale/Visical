#pragma once
#include <gui_elements/base_widget/BaseWidgetList.hpp>


// Forward declarations
class RigCameraWidget;


/**
 * @brief A scrollable UI container that manages and displays a virtual list of RigCameraWidget.
 */
class RigCameraWidgetList : public BaseWidgetList
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RigCameraWidgetList(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxVSCROLL | wxSIMPLE_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~RigCameraWidgetList() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Instantiates a new RigCameraWidget and appends it to the end of the list view.
     */
    bool AppendCamera(const wxString& cameraId);

    /**
    * @brief Retrieves a camera widget instance by its unique identifier string.
    * @param cameraId The unique string identifier of the target camera widget.
    * @return A shared pointer to the requested CameraWidget, or nullptr if not found.
    */
    std::shared_ptr<RigCameraWidget> GetWidget(const wxString& cameraId);

    /**
    * @brief Retrieves a vector of camera widgets.
    * @return A vector of RigCameraWidget.
    */
    std::vector<std::shared_ptr<RigCameraWidget>> GetAllWidgets();

    /**
     * @brief Removes a camera widget from the UI list and destroys its tracking references.
     * @param toRemoveId The unique string identifier of the camera to remove.
     */
    void RemoveCamera(const wxString& toRemoveId);

    /**
     * @brief Returns the selected camera id, if any.
     * @return camera id if there is a selected camera, std::nullopt otherwise.
     */
    std::optional<wxString> GetSelectedCameraId() const;

private:
    void RemoveSelectedWidgetImpl(const std::shared_ptr<BaseWidget>& baseWidget) override;

    void RemoveAllWidgetsImpl() override;


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnCameraIdChanged(wxCommandEvent& event);

private:
    std::unordered_map<wxString, std::shared_ptr<RigCameraWidget>> m_cameraIdtoItem;

    std::unordered_map<std::shared_ptr<RigCameraWidget>, wxString> m_itemToCameraId;
};