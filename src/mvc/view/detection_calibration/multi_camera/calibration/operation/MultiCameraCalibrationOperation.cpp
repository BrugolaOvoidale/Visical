#include "MultiCameraCalibrationOperation.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/bmpbuttn.h>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <gui_elements/busy_overlay/BusyOverlay.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetPanel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>
#include "MultiCameraCalibrationSummary.hpp"
#include "MultiCameraCalibrationSummaryNotebook.hpp"
#include "MultiCameraCalibrationSummaryPanel.hpp"
#include "MultiCameraCalibrationCamerasPanel.hpp"


MultiCameraCalibrationOperation::MultiCameraCalibrationOperation(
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

    SetUiState(UiState::IDLE);
}

///////////////////////////////////////////////////////////////////////

void MultiCameraCalibrationOperation::SetUiState(UiState uiState)
{
    m_uiState = uiState;

    switch (uiState)
    {
    case UiState::IDLE:
        IdleMode();

        break;

    case UiState::CALIBRATION:
        CalibrationMode();

        break;

    default:
        break;
    }

    Layout();
}

MultiCameraCalibrationOperation::UiState MultiCameraCalibrationOperation::GetUiState() const
{
    return m_uiState;
}

MultiCameraCalibrationSummary* MultiCameraCalibrationOperation::GetSummaryPanel() const
{
    return m_summaryPanel;
}

MultiCameraCalibrationCamerasPanel* MultiCameraCalibrationOperation::GetCamerasPanel() const
{
    return m_camerasPanel;
}

CalibrationDatasetPanel* MultiCameraCalibrationOperation::GetDatasetPanel() const
{
    return m_calibDatasetPanel;
}

EvaluationPanel* MultiCameraCalibrationOperation::GetEvaluationPanel() const
{
    return m_evaluationPanel;
}

//////////////////////////////////////////////////////////////////////////////////////

void MultiCameraCalibrationOperation::BuildUI()
{
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);
    wxBoxSizer* mainContentSizer = new wxBoxSizer(wxHORIZONTAL);

    // Left side
    wxBoxSizer* leftSideSizer = new wxBoxSizer(wxVERTICAL);

    m_summaryPanel = new MultiCameraCalibrationSummary(this);
    leftSideSizer->Add(m_summaryPanel, 1, wxEXPAND | wxALL, 0);

    m_camerasPanel = new MultiCameraCalibrationCamerasPanel(this);
    leftSideSizer->Add(m_camerasPanel, 1, wxEXPAND | wxALL, 0);

    // Right side
    wxBoxSizer* rightSideSizer = new wxBoxSizer(wxVERTICAL);

    m_calibDatasetPanel = new CalibrationDatasetPanel(this);
    m_calibDatasetPanel->SetMinSize(FromDIP(wxSize(280, 50)));
    rightSideSizer->Add(m_calibDatasetPanel, 1, wxEXPAND | wxALL, 0);

    m_evaluationPanel = new EvaluationPanel(this);
    m_evaluationPanel->SetMinSize(FromDIP(wxSize(280, 40)));
    rightSideSizer->Add(m_evaluationPanel, 1, wxEXPAND | wxALL, 0);

    mainContentSizer->Add(leftSideSizer, 1, wxEXPAND | wxALL, 0);
    mainContentSizer->Add(rightSideSizer, 1, wxEXPAND | wxALL, 0);

    vbox->Add(mainContentSizer, 1, wxEXPAND | wxALL, 0);

    SetSizer(vbox);
}

void MultiCameraCalibrationOperation::IdleMode()
{
    for (const auto& p : m_summaryPanel->GetSummaryNotebook()->GetAllCameraPages())
    {
        p->IdleMode();
    }

    m_calibDatasetPanel->SetUiState(CalibrationDatasetPanel::UiState::IDLE);

    m_camerasPanel->EnableDevicesList();

    m_evaluationPanel->Enable();
}

void MultiCameraCalibrationOperation::CalibrationMode()
{
    for (const auto& p : m_summaryPanel->GetSummaryNotebook()->GetAllCameraPages())
    {
        p->BusyMode();
    }

    m_calibDatasetPanel->SetUiState(CalibrationDatasetPanel::UiState::BUSY);

    m_camerasPanel->EnableDevicesList(false);

    m_evaluationPanel->Disable();
}
