#pragma once
#include <memory>
#include <wx/bitmap.h>
#include <gui_elements/base_widget/BaseWidget.hpp>


// Forward declarations
class wxBitmapToggleButton;
class wxTextCtrl;


/**
 * @brief A graphic component handling the display for an individual camera on a rig.
 */
class RigCameraWidget : public BaseWidget
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new CameraOnRig Widget.
     * @param parent Pointer to the parent window layer.
     * @param cameraId Id of the camera.
     */
    RigCameraWidget(
        wxWindow* parent,
        const wxString& cameraId = wxEmptyString
    );

    ~RigCameraWidget() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Set the id of the camera. */
    void SetCameraId(const wxString&);

    /** @brief Retrieves the id of the camera. */
    const wxString& GetCameraId() const;

    /** @brief Set if the camera id can be edited. */
	void EnableIdEdit(bool enable = true);

    /** @brief Returns if the camera id can be edited. */
    bool CanEditId() const;

    /**
     * @brief Set this camera as the reference of the rig.
     * @param isReference true as the reference.
     */
    void SetReference(bool isReference);

    /** @brief Returns if this camera is the refrence in the rig. */
    bool IsReference() const;

private:
    wxPanel* CreateHeader() override;

    void InitializeImpl() override;

    void SetDescriptionImpl() override;

    void DoSetReference();

    void DoSetCameraId();

    void DoEnableIdEdit();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void WidgetClickImpl(const wxMouseEvent& event) override;

    void OnCameraReference(wxCommandEvent& event);

    void OnEditCameraId(wxEvent& event);

private:
    // Flag indicating if this camera is the reference camera in the rig.
    bool m_isReference{ false };

    // Unique identifier string for the managed camera.
    wxString m_cameraId;

	// Flag indicating if the camera id can be edited by the user.
	bool m_isIdEditable{ true };

    // Button for setting this camera as the reference in the rig.
    wxBitmapToggleButton* m_referenceButton{ nullptr };

    // Text element displaying the camera Id.
    wxTextCtrl* m_cameraIdTxt{ nullptr };
};
