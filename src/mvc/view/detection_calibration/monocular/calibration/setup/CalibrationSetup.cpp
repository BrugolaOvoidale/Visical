#include "CalibrationSetup.hpp"
#include <wx/sizer.h>
#include <wx/bmpbuttn.h>
#include <wx/checkbox.h>
#include <wx/statbox.h>
#include <gui_elements/parameter/ParameterWidget.hpp>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <parameter/ParameterInfo.hpp>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>


static const wxString CAMERA_INTRINSICS{ "Calibration parameters" };

static const wxString DEFAULT_STRING{ " - Default" };

//////////////////////////////////

CalibrationSetup::CalibrationSetup(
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

//////////////////////////////////

void CalibrationSetup::CheckAutoCalibrateOnNewDataset(bool check)
{
    m_autoCalibOnNewDataset->SetValue(check);
}

bool CalibrationSetup::IsAutoCalibrateOnNewDatasetChecked() const
{
    return m_autoCalibOnNewDataset->GetValue();
}

void CalibrationSetup::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
        case ParameterLocation::SETUP:
            m_calibParamsList->SetParameters(params);

            break;

        default:
            break;
    }
}

void CalibrationSetup::UpdateParameter(const std::shared_ptr<ParameterInfo>& param)
{
    std::shared_ptr<ParameterWidget> widget = m_calibParamsList->GetWidget(param->name(), param->category());
    if (widget)
        widget->Update(param);
}

void CalibrationSetup::MarkParameterAsDirty(
    const wxString& paramId,
    const wxString& categoryId,
    bool isDirty)
{
    std::shared_ptr<ParameterWidget> widget = m_calibParamsList->GetWidget(paramId, categoryId);
    if (widget)
        widget->MarkAsDirty(isDirty);
}

void CalibrationSetup::UpdateCalibrationParametersLabel(const std::optional<wxString>& tag)
{
    wxStaticBox* box = m_camParamsBox->GetStaticBox();

    if (tag.has_value())
    {
        box->SetLabel(CAMERA_INTRINSICS + " - " + tag.value());
    }
    else
    {
        box->SetLabel(CAMERA_INTRINSICS + DEFAULT_STRING);
    }
}

//////////////////////////////////

void CalibrationSetup::BuildUI()
{
    // Use a vertical BoxSizer to stack the sections
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);

    // Load and Save 
    wxBoxSizer* settingsSizer = new wxBoxSizer(wxHORIZONTAL);

    wxBitmap openBitmap(wxImage("resources/open.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_loadConfig = new wxBitmapButton(this, wxID_ANY, openBitmap);
    m_loadConfig->SetToolTip("Load Calibration settings");
    m_loadConfig->Bind(wxEVT_BUTTON, &CalibrationSetup::OnLoadSettings, this);

    settingsSizer->Add(m_loadConfig, 0);


    wxBitmap saveBitmap(wxImage("resources/save.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH));
    m_saveConfig = new wxBitmapButton(this, wxID_ANY, saveBitmap);
    m_saveConfig->SetToolTip("Save Calibration settings to file");
    m_saveConfig->Bind(wxEVT_BUTTON, &CalibrationSetup::OnSaveSettings, this);
    settingsSizer->Add(m_saveConfig, 0);

    vbox->Add(settingsSizer, 0);


    // Calibration Settings Box
    wxStaticBoxSizer* calibSettingsBox = new wxStaticBoxSizer(wxVERTICAL, this, "Calibration settings");

    m_autoCalibOnNewDataset = new wxCheckBox(this, wxID_ANY, "Auto-calibrate on new dataset");

    calibSettingsBox->Add(m_autoCalibOnNewDataset, 0, wxALL, 0);

    vbox->Add(calibSettingsBox, 0, wxEXPAND | wxALL, 0);


    // Load and Save Model params
    wxBoxSizer* modelParamsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_loadModelParams = new wxBitmapButton(this, wxID_ANY, openBitmap);
    m_loadModelParams->SetToolTip("Load Calibration parameters");
    m_loadModelParams->Bind(wxEVT_BUTTON, &CalibrationSetup::OnLoadModelConfig, this);

    modelParamsSizer->Add(m_loadModelParams, 0);


    m_saveModelParams = new wxBitmapButton(this, wxID_ANY, saveBitmap);
    m_saveModelParams->SetToolTip("Save Calibration parameters to file");
    m_saveModelParams->Bind(wxEVT_BUTTON, &CalibrationSetup::OnSaveModelConfig, this);
    modelParamsSizer->Add(m_saveModelParams, 0);

    vbox->Add(modelParamsSizer, 0);


    // Calibration parameters
    m_camParamsBox = new wxStaticBoxSizer(wxVERTICAL, this, CAMERA_INTRINSICS+ DEFAULT_STRING);

    m_calibParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    m_camParamsBox->Add(m_calibParamsList, 1, wxEXPAND | wxALL, 0);

    vbox->Add(m_camParamsBox, 1, wxEXPAND | wxALL, 0);  // Add to vertical layout

    // Set the sizer
    SetSizer(vbox);
}

void CalibrationSetup::OnLoadSettings(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LOAD_SETTINGS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void CalibrationSetup::OnSaveSettings(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SAVE_SETTINGS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void CalibrationSetup::OnLoadModelConfig(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LOAD_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void CalibrationSetup::OnSaveModelConfig(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SAVE_MODEL_PARAMS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}
