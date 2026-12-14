#pragma once
#include <memory>
#include <wx/panel.h>
#include <mvc/view/BaseView.hpp>


// Forward declarations
class wxRadioButton;
class wxBitmapButton;
class GeometryPanel;
class DetectionParametersPanel;


class DetectionSetup : public BaseView, public wxPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionSetup(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~DetectionSetup() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void FileMode();

    /** @brief  */
    void CameraMode();

    /** @brief  */
    GeometryPanel* GetGeometryPanel() const;

    /** @brief  */
    DetectionParametersPanel* GetDetectionParametersPanel() const;

private:
    void BuildUI();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnLoadSettings(wxCommandEvent& event);

    void OnSaveSettings(wxCommandEvent& event);

    void OnLoadModelConfig(wxCommandEvent& event);

    void OnSaveModelConfig(wxCommandEvent& event);

    void OnImageSourceToFile(wxCommandEvent& event);

    void OnImageSourceToCamera(wxCommandEvent& event);

    void OnOpenCameraAssistant(wxCommandEvent& event);

private:
    wxBitmapButton* m_loadConfig;

    wxBitmapButton* m_saveConfig;

    wxRadioButton* m_imageFilesRadio;

    wxRadioButton* m_imgAcqAssistRadio;

    wxBitmapButton* m_cameraManager;

    wxBitmapButton* m_loadModelParams;

    wxBitmapButton* m_saveModelParams;

    GeometryPanel* m_geometryPanel;

    DetectionParametersPanel* m_detectionParametersPanel;
};