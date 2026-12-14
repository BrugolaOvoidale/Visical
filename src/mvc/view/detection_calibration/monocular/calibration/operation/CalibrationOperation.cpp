#include "CalibrationOperation.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/bmpbuttn.h>
#include <gui_elements/parameter/ParameterWidgetList.hpp>
#include <gui_elements/busy_overlay/BusyOverlay.hpp>
#include "CalibrationSummaryPanel.hpp"
#include "CalibrationDatasetPanel.hpp"
#include "CalibrationCamerasPanel.hpp"
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>


CalibrationOperation::CalibrationOperation(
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

void CalibrationOperation::SetUiState(UiState uiState)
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

CalibrationOperation::UiState CalibrationOperation::GetUiState() const
{
    return m_uiState;
}

CalibrationSummaryPanel* CalibrationOperation::GetSummaryPanel() const
{
    return m_summaryPanel;
}

CalibrationCamerasPanel* CalibrationOperation::GetCamerasPanel() const
{
    return m_camerasPanel;
}

CalibrationDatasetPanel* CalibrationOperation::GetDatasetPanel() const
{
    return m_calibDatasetPanel;
}

EvaluationPanel* CalibrationOperation::GetEvaluationPanel() const
{
    return m_evaluationPanel;
}

//////////////////////////////////////////////////////////////////////////////////////

void CalibrationOperation::BuildUI()
{
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);
    wxBoxSizer* mainContentSizer = new wxBoxSizer(wxHORIZONTAL);

    // Left side
    wxBoxSizer* leftSideSizer = new wxBoxSizer(wxVERTICAL);

    m_summaryPanel = new CalibrationSummaryPanel(this);
    leftSideSizer->Add(m_summaryPanel, 1, wxEXPAND | wxALL, 0);

    m_camerasPanel = new CalibrationCamerasPanel(this);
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

void CalibrationOperation::IdleMode()
{
    m_summaryPanel->IdleMode();

    m_calibDatasetPanel->SetUiState(CalibrationDatasetPanel::UiState::IDLE);

    m_camerasPanel->EnableDevicesList();

    m_evaluationPanel->Enable();
}

void CalibrationOperation::CalibrationMode()
{
    m_summaryPanel->BusyMode();

    m_calibDatasetPanel->SetUiState(CalibrationDatasetPanel::UiState::BUSY);

    m_camerasPanel->EnableDevicesList(false);

    m_evaluationPanel->Disable();
}
