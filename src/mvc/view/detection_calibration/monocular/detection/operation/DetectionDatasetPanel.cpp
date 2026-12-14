#include "DetectionDatasetPanel.hpp"
#include <wx/sizer.h>
#include <wx/bmpbuttn.h>
#include <wx/generic/statbmpg.h>
#include <wx/animate.h>
#include <wx/stattext.h>
#include <wx/checkbox.h>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include "DetectionDatasetPanelEvents.hpp"
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetList.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidget.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetEvents.hpp>


DetectionDatasetPanel::DetectionDatasetPanel(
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

/////////////////////////////////////////////

void DetectionDatasetPanel::SetUiState(UiState uiState)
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

        case UiState::LIVE:
            LiveMode();

            break;

        default:
            break;
    }
}

DetectionDatasetPanel::UiState DetectionDatasetPanel::GetUiState() const
{
    return m_uiState;
}

const DetectionDatasetPanel::DatasetStatus& DetectionDatasetPanel::GetDatasetStatus() const
{
    return m_datasetStatus;
}

void DetectionDatasetPanel::SetFeedLabel(const wxString& label)
{
    m_feedTxt->SetLabel(label);
    Layout();

}

void DetectionDatasetPanel::SetAutoCapture(bool checked)
{
    m_autoCaptureCheckBox->SetValue(checked);
}

void DetectionDatasetPanel::UnselectEntry()
{
    m_entriesList->UnselectWidget();
}

bool DetectionDatasetPanel::IsEntrySelected() const
{
    return m_entriesList->GetSelectedEntryId().has_value();
}

std::optional<std::uint32_t> DetectionDatasetPanel::GetSelectedEntry() const
{
    return m_entriesList->GetSelectedEntryId();
}

bool DetectionDatasetPanel::UpdateEntry(
    const DatasetEntryDTO& entryDTO,
    bool needAttention)
{
    const std::uint32_t entryId = entryDTO.GetMapId();

    std::shared_ptr<DatasetEntryWidget> widget = m_entriesList->GetWidget(entryId);
    if (!widget)
        return false;

    RemoveEntryContribution(entryId);

    widget->Update(entryDTO);

    if (needAttention && entryId != m_attentionEntry)
    {
        if (m_attentionEntry) m_entriesList->GetWidget(m_attentionEntry)->SetAttention(false);

        widget->SetAttention(true);

        m_attentionEntry = entryId;
    }

    AddEntryContribution(entryId);

    return true;
}

bool DetectionDatasetPanel::AppendEntry(
    const DatasetEntryDTO& entryDTO,
    bool needAttention)
{
    const std::uint32_t entryId = entryDTO.GetMapId();

    if (m_entriesList->GetWidget(entryId))
        return false;

    const bool appendSuccess = m_entriesList->AppendEntry(
        std::make_shared<DatasetEntryWidget>(m_entriesList, entryDTO)
    );

    if (appendSuccess)
    {
        AddEntryContribution(entryId);

        if (needAttention)
        {
            if (m_attentionEntry) m_entriesList->GetWidget(m_attentionEntry)->SetAttention(false);

            m_entriesList->GetWidget(entryId)->SetAttention(true);

            m_attentionEntry = entryId;
        }
    }

    return appendSuccess;
}

void DetectionDatasetPanel::SelectEntry(std::uint32_t id)
{
    m_entriesList->SelectEntry(id);
}

void DetectionDatasetPanel::RemoveEntry(std::uint32_t id)
{
    if (id == m_attentionEntry)
        m_attentionEntry = 0;

    RemoveEntryContribution(id);

    m_entriesList->RemoveEntry(id);
}

void DetectionDatasetPanel::RemoveAllEntries()
{
    m_entriesList->RemoveAllWidgets();

    m_datasetStatus.Clear();

    m_attentionEntry = 0;

    DatasetUpdated();
}

void DetectionDatasetPanel::FileMode()
{
    // Feed Panel
    m_snapBtn->Hide();

    m_liveCheckBox->Hide();

    m_autoCaptureCheckBox->Hide();

    m_loadImgBtn->Show();

    m_feedPanel->GetParent()->Layout();
}

void DetectionDatasetPanel::CameraMode()
{
    // Feed Panel
    m_snapBtn->Show();

    m_liveCheckBox->Show();

    m_autoCaptureCheckBox->Show();

    m_loadImgBtn->Hide();

    m_feedPanel->GetParent()->Layout();
}

/////////////////////////////////////////////

void DetectionDatasetPanel::BuildUI()
{
    // Detection / Calibration Section
    wxStaticBoxSizer* m_calibBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "Detection");

    // Create Main Vertical Layout
    wxBoxSizer* mainVerticalSizer = new wxBoxSizer(wxVERTICAL);

    // Feed Panel (full width)
    m_feedPanel = CreateFeedPanel(this);
    mainVerticalSizer->Add(m_feedPanel, 0/*, wxEXPAND | wxALL, 0*/);

    // Bottom Row: Board List + Controls
    wxBoxSizer* bottomVerticalSizer = new wxBoxSizer(wxVERTICAL);

    // Load and Save
    wxBoxSizer* buttonsSizer = new wxBoxSizer(wxHORIZONTAL);

    wxImage openImage("resources/open.png", wxBITMAP_TYPE_PNG);
    openImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_loadImgBtn = new wxBitmapButton(this, wxID_ANY, openImage);
    m_loadImgBtn->SetToolTip("Load images from file");
    m_loadImgBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnLoadImage, this);
    buttonsSizer->Add(m_loadImgBtn, 0);


    wxImage saveImage("resources/save.png", wxBITMAP_TYPE_PNG);
    saveImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_saveImgBtn = new wxBitmapButton(this, wxID_ANY, saveImage);
    m_saveImgBtn->SetToolTip("Save images to file");
    m_saveImgBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnSaveAllEntries, this);
    buttonsSizer->Add(m_saveImgBtn, 0);


    wxImage minusImage("resources/minus.png", wxBITMAP_TYPE_PNG);
    minusImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_removeEntry = new wxBitmapButton(this, wxID_ANY, minusImage);
    m_removeEntry->SetToolTip("Remove selected board");
    m_removeEntry->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnRemoveEntry, this);
    buttonsSizer->Add(m_removeEntry, 0);


    wxImage broomImage("resources/broom.png", wxBITMAP_TYPE_PNG);
    broomImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_removeAllEntries = new wxBitmapButton(this, wxID_ANY, broomImage);
    m_removeAllEntries->SetToolTip("Remove all boards");
    m_removeAllEntries->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnRemoveAllEntries, this);
    buttonsSizer->Add(m_removeAllEntries, 0);


    // Image pre-process
    wxImage preprocessImage("resources/image_preprocess.png", wxBITMAP_TYPE_PNG);
    preprocessImage.Rescale(18, 18, wxIMAGE_QUALITY_HIGH);

    m_imgPreProcBtn = new wxBitmapButton(this, wxID_ANY, preprocessImage);
    m_imgPreProcBtn->SetToolTip("Open image pre-process settings");
    m_imgPreProcBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnImagePreProcess, this);
    buttonsSizer->Add(m_imgPreProcBtn, 0);


    buttonsSizer->AddStretchSpacer(1);


    // Accept dataset
    m_acceptDatasetBtn = new wxButton(this, wxID_ANY, "Accept dataset");
    m_acceptDatasetBtn->SetToolTip("Accept detected boards for calibration step");
    m_acceptDatasetBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnAcceptDataset, this);
    buttonsSizer->Add(m_acceptDatasetBtn, 0);

    bottomVerticalSizer->Add(buttonsSizer, 0, wxEXPAND);

    // Boards List
    m_entriesList = new DatasetEntryWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);
    m_entriesList->Bind(GUI_ENTRY_CLICK, &DetectionDatasetPanel::OnEntryClick, this);

    bottomVerticalSizer->Add(m_entriesList, 1, wxEXPAND | wxALL, 0);


    // Combine into Main Vertical Layout
    mainVerticalSizer->Add(bottomVerticalSizer, 1, wxEXPAND | wxALL, 0);

    m_calibBox->Add(mainVerticalSizer, 1, wxEXPAND | wxALL, 0);

    SetSizer(m_calibBox);
}

wxPanel* DetectionDatasetPanel::CreateFeedPanel(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent);

    //
    wxBoxSizer* feedSizer = new wxBoxSizer(wxHORIZONTAL);

    m_feedIcon = new wxAnimationCtrl(panel, wxID_ANY, wxNullAnimation, wxDefaultPosition, FromDIP(wxSize(24, 24)));
    if (m_feedIcon->LoadFile("resources/gray_dot.gif"))
    {
        m_feedIcon->Stop(); // Stop the animation
        // m_feedIcon->SetBackgroundColour(GetBackgroundColour());
    }
    m_feedIcon->SetToolTip("Current activity");

    m_feedTxt = new wxStaticText(panel, wxID_ANY, "---");

    wxButton* stopBtn = new wxButton(panel, wxID_ANY, "Stop");
    stopBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnStop, this);

    feedSizer->Add(m_feedIcon, 0, wxALL | wxALIGN_CENTER_VERTICAL, 0);
    feedSizer->AddSpacer(6);
    feedSizer->Add(m_feedTxt, 1, wxALL | wxALIGN_CENTER_VERTICAL, 0);
    feedSizer->AddSpacer(6);
    feedSizer->Add(stopBtn, 0, wxALIGN_LEFT | wxALL, 0);
    //

    //
    wxBoxSizer* btnSizer = new wxBoxSizer(wxHORIZONTAL);

    m_snapBtn = new wxButton(panel, wxID_ANY, "Snap");
    m_snapBtn->Bind(wxEVT_BUTTON, &DetectionDatasetPanel::OnSnap, this);

    m_liveCheckBox = new wxCheckBox(panel, wxID_ANY, "Live Camera");
    m_liveCheckBox->Bind(wxEVT_CHECKBOX, &DetectionDatasetPanel::OnLive, this);

    m_autoCaptureCheckBox = new wxCheckBox(panel, wxID_ANY, "Auto capture");
    m_autoCaptureCheckBox->Bind(wxEVT_CHECKBOX, &DetectionDatasetPanel::OnAutoCapture, this);
    PersistentToolTip::SetToolTip(
        m_autoCaptureCheckBox,
        "Each valid entry with no evaluation issues,\n"
        "will be captured if they will make a score\n"
        "contribution of at least 0.1 % in a per-sequence evaluation check"
    );



    btnSizer->Add(m_snapBtn, 0, wxALL | wxALIGN_CENTER_VERTICAL, 0);
    btnSizer->Add(m_liveCheckBox, 0, wxALL | wxALIGN_CENTER_VERTICAL, 0);
    btnSizer->Add(m_autoCaptureCheckBox, 0, wxALL | wxALIGN_CENTER_VERTICAL, 0);
    //


    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);
    mainSizer->Add(feedSizer, 0, wxEXPAND | wxALL, 0);
    mainSizer->Add(btnSizer, 0, wxALIGN_LEFT | wxALL, 0);
    mainSizer->AddSpacer(6);

    panel->SetSizer(mainSizer);

    return panel;
}

void DetectionDatasetPanel::RemoveEntryContribution(std::uint32_t entryId)
{
    std::shared_ptr<DatasetEntryWidget> entry = m_entriesList->GetWidget(entryId);

    if (!entry) return;

    m_datasetStatus.total -= 1;

    if (entry->GetStatus() == DatasetEntryDTO::Status::DETECTED)
        m_datasetStatus.detected--;

    switch (entry->GetEvaluationStatus())
    {
        case DatasetEntryDTO::EvaluationStatus::GOOD:
            m_datasetStatus.good--;
            break;

        case DatasetEntryDTO::EvaluationStatus::HAS_ISSUES:
            m_datasetStatus.haveIssues--;
            break;

        default:
            break;
    }

    DatasetUpdated();
}

void DetectionDatasetPanel::AddEntryContribution(std::uint32_t entryId)
{
    std::shared_ptr<DatasetEntryWidget> entry = m_entriesList->GetWidget(entryId);

    if (!entry) return;

    m_datasetStatus.total += 1;

    if (entry->GetStatus() == DatasetEntryDTO::Status::DETECTED)
        m_datasetStatus.detected++;

    switch (entry->GetEvaluationStatus())
    {
    case DatasetEntryDTO::EvaluationStatus::GOOD:
        m_datasetStatus.good++;
        break;

    case DatasetEntryDTO::EvaluationStatus::HAS_ISSUES:
        m_datasetStatus.haveIssues++;
        break;

    default:
        break;
    }

    DatasetUpdated();
}

void DetectionDatasetPanel::DatasetUpdated()
{
    UpdateAcceptDatasetBtn();

    UpdateSaveImagesBtn();

    UpdateRemoveEntryBtn();

    UpdateRemoveAllEntriesBtn();
}

void DetectionDatasetPanel::IdleMode()
{
    if (m_feedIcon->LoadFile("resources/gray_dot.gif"))
    {
        m_feedIcon->Stop(); // Stop the animation
    }

    m_liveCheckBox->SetValue(false);

    m_loadImgBtn->Enable();

    UpdateSaveImagesBtn();

    UpdateRemoveEntryBtn();

    UpdateRemoveAllEntriesBtn();

    m_imgPreProcBtn->Enable();

    UpdateAcceptDatasetBtn();

    UpdateCameraFeedBtns();
}

void DetectionDatasetPanel::BusyMode()
{
    if (m_feedIcon->LoadFile("resources/progress.gif"))
    {
        m_feedIcon->Play(); // Start the animation
    }

    m_loadImgBtn->Disable();

    UpdateSaveImagesBtn();

    UpdateRemoveEntryBtn();

    UpdateRemoveAllEntriesBtn();

    UpdateAcceptDatasetBtn();

    UpdateCameraFeedBtns();
}

void DetectionDatasetPanel::LiveMode()
{
    IdleMode();

    if (m_feedIcon->LoadFile("resources/recording.gif"))
    {
        m_feedIcon->Play(); // Start the animation
    }

    m_liveCheckBox->SetValue(true);

    UpdateAcceptDatasetBtn();

    UpdateSaveImagesBtn();

    UpdateRemoveEntryBtn();

    UpdateRemoveAllEntriesBtn();

    UpdateCameraFeedBtns();
}

void DetectionDatasetPanel::UpdateAcceptDatasetBtn()
{
    const bool enable = m_datasetStatus.detected > 0 && m_uiState == UiState::IDLE;

    if (m_acceptDatasetBtn->IsEnabled() != enable)
        m_acceptDatasetBtn->Enable(enable);
}

void DetectionDatasetPanel::UpdateSaveImagesBtn()
{
    const bool enable = m_datasetStatus.total > 0 && m_uiState == UiState::IDLE;

    if (m_saveImgBtn->IsEnabled() != enable)
        m_saveImgBtn->Enable(enable);
}

void DetectionDatasetPanel::UpdateRemoveEntryBtn()
{
    const bool enable = m_entriesList->GetSelectedEntryId().has_value() && (m_uiState == UiState::IDLE || m_uiState == UiState::LIVE);

    if (m_removeEntry->IsEnabled() != enable)
        m_removeEntry->Enable(enable);
}

void DetectionDatasetPanel::UpdateRemoveAllEntriesBtn()
{
    const bool enable = m_datasetStatus.total > 0 && (m_uiState == UiState::IDLE || m_uiState == UiState::LIVE);

    if (m_removeAllEntries->IsEnabled() != enable)
        m_removeAllEntries->Enable(enable);
}

void DetectionDatasetPanel::UpdateCameraFeedBtns()
{
    const bool enable = (m_uiState == UiState::IDLE || m_uiState == UiState::LIVE);

    if (m_snapBtn->IsEnabled() != enable)
        m_snapBtn->Enable(enable);

    if (m_liveCheckBox->IsEnabled() != enable)
        m_liveCheckBox->Enable(enable);
}

void DetectionDatasetPanel::OnEntryClick(DatasetEntryEvent& event)
{
    UpdateRemoveEntryBtn();

    event.Skip();
}

void DetectionDatasetPanel::OnRemoveEntry(wxCommandEvent& event)
{
    const std::optional<std::uint32_t> selectedBoard = m_entriesList->GetSelectedEntryId();
    if (selectedBoard.has_value())
    {
        // Let the parent know this board was clicked
        DatasetEntryEvent evt(GUI_DET_REMOVE_BOARD, GetId());
        evt.SetEntryId(selectedBoard.value());

        // Send it to parent
        ProcessEvent(evt);         // sends to this and upwards
    }
}

void DetectionDatasetPanel::OnRemoveAllEntries(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_DET_REMOVE_ALL_BOARDS, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnLoadImage(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LOAD_IMAGE, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnSnap(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SNAP_CAMERA, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnLive(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_LIVE_CAMERA, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnStop(wxCommandEvent& event)
{
    wxCommandEvent evt(GUI_STOP_SESSION, GetId());

    ProcessEvent(evt);
}

void DetectionDatasetPanel::OnAutoCapture(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_AUTO_CAPTURE, GetId());
    evt.SetInt(m_autoCaptureCheckBox->GetValue());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnSaveAllEntries(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_SAVE_IMAGE, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnImagePreProcess(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_IMAGE_PREPROC, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

void DetectionDatasetPanel::OnAcceptDataset(wxCommandEvent& event)
{
    // Let the parent know this board was clicked
    wxCommandEvent evt(GUI_ACCEPT_DATASET, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}
