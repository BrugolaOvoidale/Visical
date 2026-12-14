#include "SetupPage.hpp"
#include <wx/sizer.h>
#include <wx/image.h>
#include <wx/bmpbuttn.h>
#include <wx/choice.h>
#include <wx/radiobut.h>
#include <wx/stattext.h>
#include <wx/statbox.h>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <gui_elements/parameter/ParameterWidget.hpp>
#include <parameter/ParameterInfo.hpp>
#include "SetupPageEvents.hpp"
#include "rig/RigPanel.hpp"
#include "rig/RigPanelEvents.hpp"
#include "rig/RigCameraWidgetEvents.hpp"


static const wxString AUTOMATIC_MODE_BRIEF{
    "This is the 'just make it work' path. It assumes no prior knowledge of the hardware and that you just want to start clicking.\n"
    "In practice, the algorithm passes empty matrices to 'cv::calibrateCamera', letting OpenCV's internal method find the true starting point from scratch.\n"
    "During detection, the app generates a heuristic initial guess for the camera matrix, based on the given image dimensions and safe standard guesses, in order to still provide a pose estimation:\n\n"
    "\tfx = fy = max(imageWidth, imageHeight)\n"
    "\tcx = imageWidth/2\n"
    "\tcy = imageHeight/2\n\n"
    "\t[fx   0  cx]\n"
    "\t[0   fy  cy]\n"
    "\t[0    0   1]\n\n"
    "Note: Pose estimation accuracy will be the lowest among the other modes."
};

static const wxString FROM_HARDWARE_MODE_BRIEF{
    "This mode strikes a balance between ease of use and mathematical convergence. By providing hardware specs, the optimization starts much closer to a plausible 'truth'.\n"
    "Will be generated a heuristic initial guess for the camera matrix, based on the provided image dimensions [px], sensor focal length [mm] and pixel pitch [mm]:\n\n"
    "\tfx = focalLen / pixelPitchWidth\n"
    "\tfy = focalLen / pixelPitchHeight\n"
    "\tcx = imageWidth/2\n"
    "\tcy = imageHeight/2\n\n"
    "\t[fx   0  cx]\n"
    "\t[0   fy  cy]\n"
    "\t[0    0   1]\n\n"
    "In practice, the algorithm passes these computed matrices to 'cv::calibrateCamera', letting OpenCV start with these intial guesses.\n"
    "Note: To ensure the optimizer respects your provided values, the 'Use initial guess' flag is automatically enabled and locked in the Calibration settings."
};

static const wxString FREE_MODE_BRIEF{
    "In this mode, all fields in the camera matrix and distortion vector are unlocked. You can manually type values or load them from file.\n"
    "Changing the distortion type will enable/disable the relevant coefficient fields.\n"
    "Note: To ensure the optimizer respects your provided values, you have to enable the 'Use initial guess' flag in the Calibration settings."
};

static const wxString CAMERA_INTRINSICS{ "Camera intrinsics" };

static const wxString DEFAULT_STRING{ " - Default" };

///////////////////////////////////////////////////////////////////////

SetupPage::SetupPage(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this), wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();

    AutomaticMode();
}

///////////////////////////////////////////////////////////////////////

void SetupPage::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
    case ParameterLocation::DISTORTION_MODEL:
        m_distModelParamsList->SetParameters(params);

        break;

    case ParameterLocation::CAMERA_INTRINSICS:
        m_camIntrinsicsList->SetParameters(params);

        break;

    case ParameterLocation::CAMERA_MATRIX:
        m_camMatrixList->SetParameters(params);

        break;
    }
}

void SetupPage::UpdateParameter(const std::shared_ptr<ParameterInfo>& param)
{
	const wxString paramId = param->name();
	const wxString categoryId = param->category();

	std::shared_ptr<ParameterWidget> widget = m_distModelParamsList->GetWidget(paramId, categoryId);
	if (widget)
		widget->Update(param);
    
    widget = m_camIntrinsicsList->GetWidget(paramId, categoryId);
	if (widget)
		widget->Update(param);
    
    widget = m_camMatrixList->GetWidget(paramId, categoryId);
	if (widget)
		widget->Update(param);
}

void SetupPage::MarkParameterAsDirty(
    const wxString& paramId,
    const wxString& categoryId,
    bool isDirty)
{
    std::shared_ptr<ParameterWidget> widget = m_distModelParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);

    widget = m_camIntrinsicsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);

    widget = m_camMatrixList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);
}

void SetupPage::SetCameraIntrinsicsMode(CameraIntrinsicsMode mode)
{
    m_cameraIntrinsicsMode = mode;

    switch (mode)
    {
        case CameraIntrinsicsMode::AUTOMATIC:
            AutomaticMode();

            break;

        case CameraIntrinsicsMode::FROM_HARDWARE:
            FromHardwareMode();

            break;

        case CameraIntrinsicsMode::FREE:
            FreeMode();

            break;

        default:
            break;
    }
}

SetupPage::CameraIntrinsicsMode SetupPage::GetCameraIntrinsicsMode() const
{
    return m_cameraIntrinsicsMode;
}

void SetupPage::UpdateCameraIntrinsicsLabel()
{
    wxStaticBox* box = m_camIntrinsicsBox->GetStaticBox();

    std::optional<wxString> cameraId = m_rigPanel->GetSelectedCamera();

    if (cameraId.has_value())
    {
        box->SetLabel(CAMERA_INTRINSICS + " - " + cameraId.value());
    }
    else
    {
        box->SetLabel(CAMERA_INTRINSICS + DEFAULT_STRING);
    }
}

RigPanel* SetupPage::GetRigPanel() const
{
    return m_rigPanel;
}

///////////////////////////////////////////////////////////////////////

void SetupPage::BuildUI()
{
    wxScrolledWindow* scrolled = new wxScrolledWindow(this, wxID_ANY);
    scrolled->SetScrollRate(10, 10);

    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);

    // Load and Save Settings
    wxBoxSizer* settingsSizer = new wxBoxSizer(wxHORIZONTAL);

    wxBitmap openBitmap(wxImage("resources/open.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_loadConfig = new wxBitmapButton(scrolled, wxID_ANY, openBitmap);
    m_loadConfig->SetToolTip("Load setup settings");
    m_loadConfig->Bind(wxEVT_BUTTON, &SetupPage::OnLoadConfig, this);

    settingsSizer->Add(m_loadConfig, 0);


    wxBitmap saveBitmap(wxImage("resources/save.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_saveConfig = new wxBitmapButton(scrolled, wxID_ANY, saveBitmap);
    m_saveConfig->SetToolTip("Save setup settings to file");
    m_saveConfig->Bind(wxEVT_BUTTON, &SetupPage::OnSaveConfig, this);
    settingsSizer->Add(m_saveConfig, 0);

    vbox->Add(settingsSizer, 0);

    m_rigPanel = new RigPanel(scrolled);

    vbox->Add(m_rigPanel, 0, wxEXPAND | wxALL, 0);


    m_camIntrinsicsBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, CAMERA_INTRINSICS + DEFAULT_STRING);

    // Camera intrinsics
    {
        wxBoxSizer* hbox = new wxBoxSizer(wxHORIZONTAL);

        wxStaticBoxSizer* calibModeBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, "Camera intrinsics mode");

        m_automaticRadio = new wxRadioButton(scrolled, wxID_ANY, "Automatic", wxDefaultPosition, wxDefaultSize, wxRB_GROUP);
        m_automaticRadio->Bind(wxEVT_RADIOBUTTON, &SetupPage::OnAutomaticMode, this);

        m_fromHardwareRadio = new wxRadioButton(scrolled, wxID_ANY, "From Hardware");
        m_fromHardwareRadio->SetMinSize(FromDIP(wxSize(150, -1)));
        m_fromHardwareRadio->SetMaxSize(FromDIP(wxSize(150, -1)));
        m_fromHardwareRadio->Bind(wxEVT_RADIOBUTTON, &SetupPage::OnFromHardwareMode, this);

        m_freeRadio = new wxRadioButton(scrolled, wxID_ANY, "Free");
        m_freeRadio->SetMinSize(FromDIP(wxSize(150, -1)));
        m_freeRadio->SetMaxSize(FromDIP(wxSize(150, -1)));
        m_freeRadio->Bind(wxEVT_RADIOBUTTON, &SetupPage::OnFreeMode, this);

        calibModeBox->AddStretchSpacer(1);
        calibModeBox->Add(m_automaticRadio, 0, wxEXPAND | wxALL, 10);
        calibModeBox->Add(m_fromHardwareRadio, 0, wxEXPAND | wxALL, 10);
        calibModeBox->Add(m_freeRadio, 0, wxEXPAND | wxALL, 10);
        calibModeBox->AddStretchSpacer(1);

        hbox->Add(calibModeBox, 0, wxEXPAND | wxALL, 0);

        wxStaticBoxSizer* modeBriefingBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, "Mode birefing");

        m_modeBriefing = new wxStaticText(scrolled, wxID_ANY, wxEmptyString);

        modeBriefingBox->Add(m_modeBriefing, 1, wxEXPAND | wxALL, 0);

        hbox->Add(modeBriefingBox, 1, wxEXPAND | wxALL, 0);
        
        m_camIntrinsicsBox->Add(hbox, 0, wxEXPAND | wxALL, 0);
    }


    // Load and Save Model params
    wxBoxSizer* modelParamsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_loadModelParams = new wxBitmapButton(scrolled, wxID_ANY, openBitmap);
    m_loadModelParams->SetToolTip("Load model parameters");
    m_loadModelParams->Bind(wxEVT_BUTTON, &SetupPage::OnLoadModelParams, this);

    modelParamsSizer->Add(m_loadModelParams, 0);


    m_saveModelParams = new wxBitmapButton(scrolled, wxID_ANY, saveBitmap);
    m_saveModelParams->SetToolTip("Save model parameters to file");
    m_saveModelParams->Bind(wxEVT_BUTTON, &SetupPage::OnSaveModelParams, this);
    modelParamsSizer->Add(m_saveModelParams, 0);

    m_camIntrinsicsBox->Add(modelParamsSizer, 0);


    wxBoxSizer* modesParamsBox = new wxBoxSizer(wxHORIZONTAL);

    // Automatic mode

    // Camera intrinsics
    m_camIntrinsicsParamsBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, "Camera intrinsics parameters");

    m_camIntrinsicsList = new ParameterWidgetList(scrolled, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_camIntrinsicsList->SetMinSize(FromDIP(wxSize(100, 100)));

    m_camIntrinsicsParamsBox->Add(m_camIntrinsicsList, 1, wxEXPAND | wxALL, 0);

    modesParamsBox->Add(m_camIntrinsicsParamsBox, 1, wxEXPAND | wxALL, 0);


    // From hardware mode

    // Distortion model parameters
    m_distModelBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, "Distortion model parameters");

    m_distModelParamsList = new ParameterWidgetList(scrolled, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_distModelParamsList->SetMinSize(FromDIP(wxSize(100, 100)));

    m_distModelBox->Add(m_distModelParamsList, 1, wxEXPAND | wxALL, 0);

    modesParamsBox->Add(m_distModelBox, 1, wxEXPAND | wxALL, 0);


    // Free mode

    // Camera matrix
    m_camMatrixBox = new wxStaticBoxSizer(wxVERTICAL, scrolled, "Camera matrix");

    m_camMatrixList = new ParameterWidgetList(scrolled, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_camMatrixList->SetMinSize(FromDIP(wxSize(100, 100)));

    m_camMatrixBox->Add(m_camMatrixList, 1, wxEXPAND | wxALL, 0);

    modesParamsBox->Add(m_camMatrixBox, 1, wxEXPAND | wxALL, 0);

    m_camIntrinsicsBox->Add(modesParamsBox, 1, wxEXPAND | wxALL, 0);

    vbox->Add(m_camIntrinsicsBox, 1, wxEXPAND | wxALL, 0);


    scrolled->SetSizer(vbox);
    scrolled->FitInside();

    // Set the sizer to the this
    wxBoxSizer* pageSizer = new wxBoxSizer(wxVERTICAL);
    pageSizer->Add(scrolled, 1, wxEXPAND | wxALL, 0);
    SetSizer(pageSizer);
}

void SetupPage::AutomaticMode()
{
    m_automaticRadio->SetValue(true);

    m_modeBriefing->SetLabel(AUTOMATIC_MODE_BRIEF);

    m_camMatrixBox->ShowItems(false);

    Layout();
}

void SetupPage::FromHardwareMode()
{
    m_fromHardwareRadio->SetValue(true);

    m_modeBriefing->SetLabel(FROM_HARDWARE_MODE_BRIEF);

    m_camMatrixBox->ShowItems(false);

    Layout();
}

void SetupPage::FreeMode()
{
    m_freeRadio->SetValue(true);

    m_modeBriefing->SetLabel(FREE_MODE_BRIEF);

    m_camMatrixBox->ShowItems(true);

    Layout();
}

void SetupPage::OnLoadConfig(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SETUP_LOAD_CONFIG, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnSaveConfig(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SETUP_SAVE_CONFIG, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnLoadModelParams(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SETUP_LOAD_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnSaveModelParams(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SETUP_SAVE_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnAutomaticMode(wxCommandEvent& event)
{
    // Let the parent know this mode was clicked
    wxCommandEvent evt(GUI_AUTOMATIC_MODE, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnFromHardwareMode(wxCommandEvent& event)
{
    // Let the parent know this mode was clicked
    wxCommandEvent evt(GUI_FROM_HARDWARE_MODE, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void SetupPage::OnFreeMode(wxCommandEvent& event)
{
    // Let the parent know this mode was clicked
    wxCommandEvent evt(GUI_FREE_MODE, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}
