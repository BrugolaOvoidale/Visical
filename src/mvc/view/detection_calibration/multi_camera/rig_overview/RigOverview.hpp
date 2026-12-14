#pragma once
#include <wx/panel.h>
#include <mvc/view/BaseView.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/EvaluatedCalibratedCamera.hpp>


// Forward declarations
class wxStaticBoxSizer;
class wxFlexGridSizer;
class wxScrolledWindow;
class CameraCalibrationCard;
class CalibratedCamera;


class RigOverview : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RigOverview(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~RigOverview() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetCameras(const std::vector<wxString>& camerasIds);

    void AddCamera(const wxString& cameraId);

    void RemoveCamera(const wxString& cameraId);

    void RemoveAllCameras();

    CameraCalibrationCard* GetCard(const wxString& cameraId);

    std::vector<wxString> GetCamerasIds() const;

private:
    void BuildUI();

private:
    wxStaticBoxSizer* m_rigBox;

    wxFlexGridSizer* m_rigSizer;

    wxScrolledWindow* m_rigScrolled;

    std::unordered_map<wxString, CameraCalibrationCard*> m_rig;
};