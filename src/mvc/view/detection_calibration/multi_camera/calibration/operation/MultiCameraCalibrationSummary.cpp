#include "MultiCameraCalibrationSummary.hpp"
#include <wx/sizer.h>
#include <wx/bmpbuttn.h>
#include <wx/stattext.h>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationResult.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationSummaryPanelEvents.hpp>
#include "MultiCameraCalibrationSummaryNotebook.hpp"
#include "MultiCameraCalibrationSummaryPanel.hpp"



static const wxString CALIB_ERROR_NULL{ "--.--" };

///////////////////////////////////////////////////////////////////////

MultiCameraCalibrationSummary::MultiCameraCalibrationSummary(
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

void MultiCameraCalibrationSummary::SetCalibrationError(double error)
{
    m_calibrationError->SetLabel(
        error >= 0.0 ?
        wxString::Format("%.2f px", error) :
        CALIB_ERROR_NULL
    );
}

void MultiCameraCalibrationSummary::ClearResult()
{
    SetCalibrationError(-1.0);

    for (const auto& page : m_camerasNotebook->GetAllCameraPages())
    {
        page->SetCalibrationError(-1.0);

        page->SetBaseline(-1.0);

        page->SetParameters({}, MultiCameraCalibrationSummaryPanel::ParameterLocation::ROTATION);

        page->SetParameters({}, MultiCameraCalibrationSummaryPanel::ParameterLocation::TRANSLATION);
    }
}

MultiCameraCalibrationSummaryNotebook* MultiCameraCalibrationSummary::GetSummaryNotebook()
{
    return m_camerasNotebook;
}

/////////////////////////////////////////////

void MultiCameraCalibrationSummary::BuildUI()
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
        m_saveCalibrationBtn->Bind(wxEVT_BUTTON, &MultiCameraCalibrationSummary::OnSaveCalibration, this);
        hBox->Add(m_saveCalibrationBtn, 0);

        calibSummaryBox->Add(hBox, 0, wxEXPAND | wxALL, 0);
    }


    // Calibration summaries List
    {
        wxBoxSizer* hBox = new wxBoxSizer(wxHORIZONTAL);

        m_camerasNotebook = new MultiCameraCalibrationSummaryNotebook(this);
        m_camerasNotebook->SetMinSize(FromDIP(wxSize(280, 40)));

        hBox->Add(m_camerasNotebook, 1, wxEXPAND | wxALL, 0);

        calibSummaryBox->Add(hBox, 1, wxEXPAND | wxALL, 0);
    }

    SetSizer(calibSummaryBox);
}

void MultiCameraCalibrationSummary::OnSaveCalibration(wxCommandEvent& event)
{
    // Let the parent know
    wxCommandEvent evt(GUI_SAVE_CALIBRATION, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}