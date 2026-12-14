#pragma once
#include <wx/panel.h>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/EvaluatedCalibratedCamera.hpp>


// Forward declarations
class wxStaticText;
class wxBitmapButton;
class wxGenericStaticBitmap;


class CameraCalibrationCard : public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CameraCalibrationCard(
        wxWindow* parent,
        const wxString& cameraId,
        wxWindowID id = wxID_ANY
    );

    
    ~CameraCalibrationCard() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetImageResolution(
        int width, 
        int height
    );

    void SetDistortionType(const wxString& distortionType);

    void SetCalibrationInfo(const EvaluatedCalibratedCamera& info);

    void Clear();

    bool IsReady() const { return m_ready; }

private:
    void BuildUI();

    wxStaticText* CreateLabel(
        wxWindow* parent,
        const wxString& text,
        int fontSize = 10
    );

    wxStaticText* CreateValue(
        wxWindow* parent,
        const wxString& text
    );

    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    //
    void OnLoad(wxCommandEvent& event);

    //
    void OnSave(wxCommandEvent& event);

private:
    wxString m_cameraId;

    bool m_ready = false;

    // Header
    wxGenericStaticBitmap* m_cameraIcon;
    wxStaticText* m_cameraName;

    // Load and Save
    wxBitmapButton* m_loadBtn;
    wxBitmapButton* m_saveBtn;

    // Status
    wxPanel* m_statusPanel;
    wxGenericStaticBitmap* m_statusIcon;
    wxStaticText* m_statusText;

    // Information
    wxStaticText* m_resolutionValue;
    wxStaticText* m_distortionTypeValue;

    // Calibration
    wxStaticText* m_viewsValue;
    wxGenericStaticBitmap* m_reprojectionWarnIcon;
    wxStaticText* m_reprojectionValue;
};