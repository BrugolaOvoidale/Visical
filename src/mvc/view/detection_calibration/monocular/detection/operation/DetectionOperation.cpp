#include "DetectionOperation.hpp"
#include <wx/sizer.h>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>
#include "DetectionDatasetPanel.hpp"
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>


DetectionOperation::DetectionOperation(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : BaseView(this), wxPanel(parent, winid, pos, size, style, name)
{
    BuildUI();

    SetUiState(UiState::IDLE);
}

///////////////////////////////////////////////////////////////////////

void DetectionOperation::SetImageSource(ImageSource imageSource)
{
    m_imageSource = imageSource;

    switch (imageSource)
    {
    case ImageSource::FILE:
        FileMode();

        break;

    case ImageSource::CAMERA:
        CameraMode();
        break;

    default:
        break;
    }
}

void DetectionOperation::SetUiState(UiState uiState)
{
    m_uiState = uiState;

    switch (uiState)
    {
    case UiState::IDLE:
        IdleMode();

        break;

    case UiState::BUSY:
        BusyMode();

        break;

    case UiState::START_LIVE:
        StartLiveMode();

        break;

    case UiState::STOP_LIVE:
        StopLiveMode();

        break;

    case UiState::LIVE:
        LiveMode();

        break;

    case UiState::BOARD_FROM_FILE:
        BoardFromFileMode();

        break;

    case UiState::BOARD_UPDATE:
        BoardUpdateMode();

        break;

    case UiState::BOARD_REEVALUATE:
        BoardReevaluateMode();

        break;

    case UiState::SEQUENCE_REEVALUATE:
        SequenceReevaluateMode();

        break;
    }
}

DetectionOperation::UiState DetectionOperation::GetUiState() const
{
    return m_uiState;
}

CamerasPanel* DetectionOperation::GetCamerasPanel() const
{
    return m_camerasPanel;
}

DetectionDatasetPanel* DetectionOperation::GetDatasetPanel() const
{
    return m_detDatasetPanel;
}

EvaluationPanel* DetectionOperation::GetEvaluationPanel() const
{
    return m_evaluationPanel;
}

//////////////////////////////////////////////////////////////////////////////////////

void DetectionOperation::BuildUI()
{
    wxBoxSizer* vbox = new wxBoxSizer(wxVERTICAL);
    wxBoxSizer* mainContentSizer = new wxBoxSizer(wxHORIZONTAL);

    // Left side
    m_camerasPanel = new CamerasPanel(this);

    // Right side
    wxBoxSizer* rightSideSizer = new wxBoxSizer(wxVERTICAL);

    m_detDatasetPanel = new DetectionDatasetPanel(this);
    m_detDatasetPanel->SetMinSize(FromDIP(wxSize(280, 50)));
    rightSideSizer->Add(m_detDatasetPanel, 1, wxEXPAND | wxALL, 0);

    m_evaluationPanel = new EvaluationPanel(this);
    m_evaluationPanel->SetMinSize(FromDIP(wxSize(280, 40)));
    rightSideSizer->Add(m_evaluationPanel, 1, wxEXPAND | wxALL, 0);

    mainContentSizer->Add(m_camerasPanel, 1, wxEXPAND | wxALL, 0);
    mainContentSizer->Add(rightSideSizer, 1, wxEXPAND | wxALL, 0);

    vbox->Add(mainContentSizer, 1, wxEXPAND | wxALL, 0);

    SetSizer(vbox);

    SetImageSource(ImageSource::FILE);
}

void DetectionOperation::FileMode()
{
    m_detDatasetPanel->FileMode();
 
    Layout();
}

void DetectionOperation::CameraMode()
{
    m_detDatasetPanel->CameraMode();

    Layout();
}

void DetectionOperation::IdleMode()
{
    m_detDatasetPanel->SetUiState(DetectionDatasetPanel::UiState::IDLE);

    m_detDatasetPanel->SetFeedLabel("---");

    m_camerasPanel->EnableDevicesList();

    m_evaluationPanel->Enable();
}

void DetectionOperation::BusyMode()
{
    m_detDatasetPanel->SetUiState(DetectionDatasetPanel::UiState::BUSY);

    m_camerasPanel->EnableDevicesList(false);

    m_evaluationPanel->Disable();
}

void DetectionOperation::LightBusyMode()
{
    m_detDatasetPanel->SetUiState(DetectionDatasetPanel::UiState::BUSY);

    m_camerasPanel->EnableDevicesList(false);
}

void DetectionOperation::StartLiveMode()
{
    BusyMode();

    m_detDatasetPanel->SetFeedLabel("Starting Live...");
}

void DetectionOperation::StopLiveMode()
{
    BusyMode();

    m_detDatasetPanel->SetFeedLabel("Stopping Live...");
}

void DetectionOperation::LiveMode()
{
    IdleMode();

    m_detDatasetPanel->SetUiState(DetectionDatasetPanel::UiState::LIVE);

    m_detDatasetPanel->SetFeedLabel("LIVE");

    //m_camerasPanel->EnableDevicesList(false);

    m_evaluationPanel->Enable();
}

void DetectionOperation::BoardFromFileMode()
{
    LightBusyMode();

    m_detDatasetPanel->SetFeedLabel("Detecting board from file...");
}

void DetectionOperation::BoardUpdateMode()
{
    LightBusyMode();

    m_detDatasetPanel->SetFeedLabel("Updating board...");
}

void DetectionOperation::BoardReevaluateMode()
{
    LightBusyMode();

    m_detDatasetPanel->SetFeedLabel("Reevaluating board...");
}

void DetectionOperation::SequenceReevaluateMode()
{
    LightBusyMode();

    m_detDatasetPanel->SetFeedLabel("Reevaluating sequence...");
}
