#include "DetectionSetup.hpp"
#include <wx/sizer.h>
#include <wx/bmpbuttn.h>
#include <wx/radiobut.h>
#include "DetectionSetupEvents.hpp"
#include "GeometryPanel.hpp"
#include "DetectionParametersPanel.hpp"
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>


DetectionSetup::DetectionSetup(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this),
    wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

////////////////////////////////

void DetectionSetup::FileMode()
{
    m_imageFilesRadio->SetValue(true);
}

void DetectionSetup::CameraMode()
{
    m_imgAcqAssistRadio->SetValue(true);
}

GeometryPanel* DetectionSetup::GetGeometryPanel() const
{
    return m_geometryPanel;
}

DetectionParametersPanel* DetectionSetup::GetDetectionParametersPanel() const
{
    return m_detectionParametersPanel;
}

////////////////////////////////

void DetectionSetup::BuildUI()
{
    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);

    // Load and Save
    wxBoxSizer* settingsSizer = new wxBoxSizer(wxHORIZONTAL);

    wxBitmap openBitmap(wxImage("resources/open.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_loadConfig = new wxBitmapButton(this, wxID_ANY, openBitmap);
    m_loadConfig->SetToolTip("Load Detection settings");
    m_loadConfig->Bind(wxEVT_BUTTON, &DetectionSetup::OnLoadSettings, this);

    settingsSizer->Add(m_loadConfig, 0);


    wxBitmap saveBitmap(wxImage("resources/save.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_saveConfig = new wxBitmapButton(this, wxID_ANY, saveBitmap);
    m_saveConfig->SetToolTip("Save Detection settings to file");
    m_saveConfig->Bind(wxEVT_BUTTON, &DetectionSetup::OnSaveSettings, this);
    settingsSizer->Add(m_saveConfig, 0);

    vbox->Add(settingsSizer, 0);

    // Image Source Box
    wxStaticBoxSizer* imgSourceBox = new wxStaticBoxSizer(wxVERTICAL, this, "Image Source");

    wxBoxSizer* imgAcqSizer = new wxBoxSizer(wxHORIZONTAL);

    m_imageFilesRadio = new wxRadioButton(this, wxID_ANY, "Files", wxDefaultPosition, wxDefaultSize, wxRB_GROUP);
    m_imageFilesRadio->Bind(wxEVT_RADIOBUTTON, &DetectionSetup::OnImageSourceToFile, this);

    m_imgAcqAssistRadio = new wxRadioButton(this, wxID_ANY, "Camera Acquisition");
    m_imgAcqAssistRadio->Bind(wxEVT_RADIOBUTTON, &DetectionSetup::OnImageSourceToCamera, this);


    wxImage imgAcqAssistImage("resources/gear.png", wxBITMAP_TYPE_PNG);
    imgAcqAssistImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);
    wxBitmap imgAcqAssistIcon(imgAcqAssistImage);
    m_cameraManager = new wxBitmapButton(this, wxID_ANY, imgAcqAssistIcon);
    m_cameraManager->Bind(wxEVT_BUTTON, &DetectionSetup::OnOpenCameraAssistant, this);

    imgSourceBox->Add(m_imageFilesRadio, 0, wxALL, 0);
    imgSourceBox->Add(imgAcqSizer, 0, wxEXPAND | wxALL, 0);

    imgAcqSizer->Add(m_imgAcqAssistRadio, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 0);
    imgAcqSizer->Add(m_cameraManager, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 0);

    vbox->Add(imgSourceBox, 0, wxEXPAND | wxALL, 0);


    // Load and Save Model params
    wxBoxSizer* modelParamsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_loadModelParams = new wxBitmapButton(this, wxID_ANY, openBitmap);
    m_loadModelParams->SetToolTip("Load Detection parameters");
    m_loadModelParams->Bind(wxEVT_BUTTON, &DetectionSetup::OnLoadModelConfig, this);

    modelParamsSizer->Add(m_loadModelParams, 0);


    m_saveModelParams = new wxBitmapButton(this, wxID_ANY, saveBitmap);
    m_saveModelParams->SetToolTip("Save Detection parameters to file");
    m_saveModelParams->Bind(wxEVT_BUTTON, &DetectionSetup::OnSaveModelConfig, this);
    modelParamsSizer->Add(m_saveModelParams, 0);

    vbox->Add(modelParamsSizer, 0);


    // Board params
    m_geometryPanel = new GeometryPanel(this);

    vbox->Add(m_geometryPanel, 1, wxEXPAND | wxALL, 0);


    // Detection parameters
    m_detectionParametersPanel = new DetectionParametersPanel(this);

    vbox->Add(m_detectionParametersPanel, 1, wxEXPAND | wxALL, 0);


    // Set the sizer
    SetSizer(vbox);
}

void DetectionSetup::OnLoadSettings(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LOAD_SETTINGS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionSetup::OnSaveSettings(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SAVE_SETTINGS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionSetup::OnLoadModelConfig(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LOAD_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionSetup::OnSaveModelConfig(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SAVE_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionSetup::OnImageSourceToFile(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_IMAGE_SOURCE_FILE, GetId());

    ProcessEvent(evt);
}

void DetectionSetup::OnImageSourceToCamera(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_IMAGE_SOURCE_CAMERA, GetId());

    ProcessEvent(evt);
}

void DetectionSetup::OnOpenCameraAssistant(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_CAMERA_ASSISTANT, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}
