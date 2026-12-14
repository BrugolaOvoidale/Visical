#include "CalibrationSummaryPanel.hpp"
#include <wx/sizer.h>
#include <wx/bmpbuttn.h>
#include <wx/stattext.h>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <gui_elements/busy_overlay/BusyOverlay.hpp>
#include "CalibrationSummaryPanelEvents.hpp"


static const wxString CALIB_ERROR_NULL{ "--.--" };

///////////////////////////////////////////////////////////////////////

CalibrationSummaryPanel::CalibrationSummaryPanel(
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

void CalibrationSummaryPanel::SetCalibrationError(double error)
{
    m_calibrationError->SetLabel(
        error >= 0.0 ?
        wxString::Format("%.2f px", error) :
        CALIB_ERROR_NULL
    );
}

void CalibrationSummaryPanel::SetParameters(
    const std::vector<std::shared_ptr<ParameterInfo>>& params,
    ParameterLocation where)
{
    switch (where)
    {
        case ParameterLocation::CAMERA_MATRIX:
            m_camMatrixParamsList->SetParameters(params);

            break;

        case ParameterLocation::DISTORTION_MODEL:
            m_distModelParamsList->SetParameters(params);

            break;

        default: 
            break;
    }
}

/////////////////////////////////////////////

void CalibrationSummaryPanel::BuildUI()
{
    // Calibration Section
    wxStaticBoxSizer* calibSummaryBox = new wxStaticBoxSizer(wxVERTICAL, this, "Calibration summary");

    {
        wxBoxSizer* hBox = new wxBoxSizer(wxHORIZONTAL);

        wxStaticText* calibErrorTxt = new wxStaticText(this, wxID_ANY, "RMS error: ");
        m_calibrationError = new wxStaticText(this, wxID_ANY, CALIB_ERROR_NULL + " px");

        wxBoxSizer* calibErrorSizer = new wxBoxSizer(wxHORIZONTAL);

        calibErrorSizer->Add(calibErrorTxt, 0);
        calibErrorSizer->Add(m_calibrationError, 0);

        hBox->Add(calibErrorSizer, 0);

        hBox->AddStretchSpacer();

        wxBitmap saveBitmap = wxImage("resources/save.png", wxBITMAP_TYPE_PNG).Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

        m_saveCalibrationBtn = new wxBitmapButton(this, wxID_ANY, saveBitmap);
        m_saveCalibrationBtn->SetToolTip("Save calibration result to file");
        m_saveCalibrationBtn->Bind(wxEVT_BUTTON, &CalibrationSummaryPanel::OnSaveCalibration, this);
        hBox->Add(m_saveCalibrationBtn, 0);

        calibSummaryBox->Add(hBox, 0, wxEXPAND | wxALL, 0);
    }


    // Calibration summaries List
    {
        wxStaticBoxSizer* camMatrixBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Camera matrix");

        m_camMatrixParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
        m_camMatrixParamsList->SetMinSize(FromDIP(wxSize(280, 40)));
        m_busyOverlayCamMatrix = new BusyOverlay(m_camMatrixParamsList);

        camMatrixBox->Add(m_camMatrixParamsList, 1, wxEXPAND | wxALL, 0);


        wxStaticBoxSizer* distModelBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Distortion model");

        m_distModelParamsList = new ParameterWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
        m_distModelParamsList->SetMinSize(FromDIP(wxSize(280, 40)));
        m_busyOverlayDistModel = new BusyOverlay(m_distModelParamsList);

        distModelBox->Add(m_distModelParamsList, 1, wxEXPAND | wxALL, 0);


        calibSummaryBox->Add(camMatrixBox, 1, wxEXPAND | wxALL, 0);
        calibSummaryBox->Add(distModelBox, 1, wxEXPAND | wxALL, 0);
    }

    SetSizer(calibSummaryBox);
}

void CalibrationSummaryPanel::IdleMode()
{
    m_saveCalibrationBtn->Enable();

    m_busyOverlayCamMatrix->ShowOverlay(false);

    m_busyOverlayDistModel->ShowOverlay(false);
}

void CalibrationSummaryPanel::BusyMode()
{
	m_saveCalibrationBtn->Disable();

	m_busyOverlayCamMatrix->ShowOverlay();

    m_busyOverlayDistModel->ShowOverlay();
}

void CalibrationSummaryPanel::OnSaveCalibration(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SAVE_CALIBRATION, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}