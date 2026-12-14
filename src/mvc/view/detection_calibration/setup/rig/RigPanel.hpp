#pragma once
#include <memory>
#include <wx/panel.h>
#include <enum/EnumTraits.hpp>


// Forward declarations
class wxRadioButton;
class wxBitmapButton;
class wxStaticBoxSizer;
class RigCameraWidgetList;


/**
 * @brief A custom wxPanel designed to manage and display camera on the rig.
 */
class RigPanel : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /**
     * @brief Context scope identifier specifying where a plugin is applied within the UI.
     */
    enum class RigType {
        MONOCULAR,          ///< Cameras Id can be freely edited;
        MULTI               ///< Cameras Id follows what the Camera Asisstant says.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RigPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

	~RigPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Sets the current rig type. */
    void SetRigType(RigType type);

    /** @brief Returns the current rig type. */
    RigType GetRigType() const;

    /** @brief Append a camera on the rig. */
    void AppendCamera(const wxString& cameraId);

    /** @brief Remove a camera from the rig. */
    void RemoveCamera(const wxString& cameraId);

    /** @brief Sets the current cameras on the rig. */
    void SetCameras(const std::vector<wxString>& rig);

    /** @brief Sets the current cameras on the rig. */
    std::vector<wxString> GetCameras() const;

    /**
     * @brief Sets reference camera.
     * There could only be one reference camera at a time.
     * @returns false if camera not found.
     */
    bool SetReferenceCamera(const wxString& cameraId);

    /** @brief Returns the current reference camera. */
    wxString GetReferenceCamera() const;

    /** @brief Returns the selected camera Id. */
    std::optional<wxString> GetSelectedCamera() const;

private:
    void BuildUI();

    void BuildRigSection();

    void MonocularMode();

    void MultiCamMode();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnChangeRigType(wxCommandEvent& event);

    void OnAddRigCamera(wxCommandEvent& event);

    void OnRemoveRigCamera(wxCommandEvent& event);

    void OnSyncRig(wxCommandEvent& event);

    void OnCameraReference(wxCommandEvent& event);

private:
    wxRadioButton* m_monocularRadio;
    wxRadioButton* m_multiRadio;
    RigType m_rigType;

    wxPanel* m_rigSectionPanel;
    wxBitmapButton* m_addCameraBtn;
    wxBitmapButton* m_removeCameraBtn;
    wxBitmapButton* m_syncCamerasBtn;
    RigCameraWidgetList* m_camOnRigList;
};


template <>
struct EnumTraits<RigPanel::RigType> {
    static constexpr std::array<std::pair<RigPanel::RigType, const char*>, 3> values{ {
    {RigPanel::RigType::MONOCULAR, "monocular"},
    {RigPanel::RigType::MULTI, "multi"},
    } };
};
