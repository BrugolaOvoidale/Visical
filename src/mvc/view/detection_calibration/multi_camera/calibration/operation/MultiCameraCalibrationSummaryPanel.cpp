#include "MultiCameraCalibrationSummaryPanel.hpp"
#include <array>
#include <string_view>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/statline.h>
#include <wx/tglbtn.h>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <gui_elements/busy_overlay/BusyOverlay.hpp>
#include <parameter/ParameterInfo.hpp>


static const wxString NULL_VALUE{ "--.--" };

static const std::array<std::string_view, 3> EULER_PARAMETERS{ "roll", "pitch", "yaw" };

///////////////////////////////////////////////////////////////////////

MultiCameraCalibrationSummaryPanel::MultiCameraCalibrationSummaryPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: wxPanel(parent, winid, pos, size, style, name)
{
	BuildUI();
}

/////////////////////////////////////////////

void MultiCameraCalibrationSummaryPanel::SetCalibrationError(double error)
{
    m_calibrationError->SetLabel(
        error >= 0.0 ?
        wxString::Format("%.2f px", error) :
        NULL_VALUE
    );
}

void MultiCameraCalibrationSummaryPanel::SetBaseline(double baseline)
{
    m_baseline->SetLabel(
        baseline >= 0.0 ?
        wxString::Format("%.2f mm", baseline) :
        NULL_VALUE
    );
}

void MultiCameraCalibrationSummaryPanel::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
        case ParameterLocation::ROTATION:
            m_rotationsParams = params;

            RefreshRotationParameters();

            break;

        case ParameterLocation::TRANSLATION:
            m_transalationParamsList->SetParameters(params);

            break;

        default: 
            break;
    }
}

void MultiCameraCalibrationSummaryPanel::ShowEulerAngles(bool show)
{
    if (m_showEulerAngles->GetValue() == show)
        return;

    m_showEulerAngles->SetValue(show);

    RefreshRotationParameters();
}

void MultiCameraCalibrationSummaryPanel::IdleMode()
{
    m_busyOverlayTranslation->ShowOverlay(false);

    m_busyOverlayRotation->ShowOverlay(false);
}

void MultiCameraCalibrationSummaryPanel::BusyMode()
{
    m_busyOverlayTranslation->ShowOverlay();

    m_busyOverlayRotation->ShowOverlay();
}

/////////////////////////////////////////////

void MultiCameraCalibrationSummaryPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);


    wxBoxSizer* calibInfoSizer = new wxBoxSizer(wxHORIZONTAL);

    wxStaticText* calibErrorTxt = new wxStaticText(this, wxID_ANY, "RMS error: ");
    m_calibrationError = new wxStaticText(this, wxID_ANY, NULL_VALUE + " px");

    calibInfoSizer->Add(calibErrorTxt, 0, wxEXPAND | wxALL, 0);
    calibInfoSizer->Add(m_calibrationError, 0, wxEXPAND | wxALL, 0);


    wxStaticLine* sep = new wxStaticLine(this, wxID_ANY, wxDefaultPosition, wxSize(1, 20), wxLI_VERTICAL);

    calibInfoSizer->Add(sep, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, 10);


    wxStaticText* baselineTxt = new wxStaticText(this, wxID_ANY, "Baseline: ");
    m_baseline = new wxStaticText(this, wxID_ANY, NULL_VALUE + " mm");

    calibInfoSizer->Add(baselineTxt, 0, wxEXPAND | wxALL, 0);
    calibInfoSizer->Add(m_baseline, 0, wxEXPAND | wxALL, 0);

    vBox->Add(calibInfoSizer, 0, wxEXPAND | wxALL, 0);


    // Calibration summaries List
    wxStaticBoxSizer* camMatrixBox = new wxStaticBoxSizer(wxVERTICAL, this, "Rotation");

    wxBoxSizer* buttonsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_showEulerAngles = new wxToggleButton(this, wxID_ANY, "Degree angles");
    m_showEulerAngles->Bind(wxEVT_TOGGLEBUTTON, &MultiCameraCalibrationSummaryPanel::OnShowEulerAngles, this);

    buttonsSizer->AddStretchSpacer();
    buttonsSizer->Add(m_showEulerAngles, 0, wxEXPAND | wxALL, 0);

    camMatrixBox->Add(buttonsSizer, 0, wxEXPAND | wxALL, 0);

    m_rotationParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_rotationParamsList->SetMinSize(FromDIP(wxSize(280, 40)));
    m_busyOverlayTranslation = new BusyOverlay(m_rotationParamsList);

    camMatrixBox->Add(m_rotationParamsList, 1, wxEXPAND | wxALL, 0);


    wxStaticBoxSizer* distModelBox = new wxStaticBoxSizer(wxVERTICAL, this, "Translation");

    m_transalationParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_transalationParamsList->SetMinSize(FromDIP(wxSize(280, 40)));
    m_busyOverlayRotation = new BusyOverlay(m_transalationParamsList);

    distModelBox->Add(m_transalationParamsList, 1, wxEXPAND | wxALL, 0);


    vBox->Add(camMatrixBox, 1, wxEXPAND | wxALL, 0);
    vBox->Add(distModelBox, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

void MultiCameraCalibrationSummaryPanel::RefreshRotationParameters()
{
    std::vector<std::shared_ptr<ParameterInfo>> vec;
    vec.reserve(3);

    if (m_showEulerAngles->GetValue())
    {
        for (const auto& eP : EULER_PARAMETERS)
        {
            auto it = std::find_if(
                m_rotationsParams.begin(), m_rotationsParams.end(),
                [eP](const std::shared_ptr<ParameterInfo>& pInfo) { return pInfo->name() == eP; }
            );

            if (it != m_rotationsParams.end())
                vec.push_back(*it);
        }
    }
    else
    {
        for (const auto& rP : m_rotationsParams)
        {
            auto it = std::find(EULER_PARAMETERS.begin(), EULER_PARAMETERS.end(), rP->name());

            if (it == EULER_PARAMETERS.end())
                vec.push_back(rP);
        }
    }

    m_rotationParamsList->SetParameters(vec);
}

void MultiCameraCalibrationSummaryPanel::OnShowEulerAngles(wxCommandEvent& event)
{
    RefreshRotationParameters();

    event.Skip();
}
