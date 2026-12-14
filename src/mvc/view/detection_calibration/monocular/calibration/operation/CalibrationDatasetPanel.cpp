#include "CalibrationDatasetPanel.hpp"
#include <wx/sizer.h>
#include <wx/button.h>
#include <numeric>
#include <gui_elements/selection_toolbar/SelectionToolbarMessages.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetList.hpp>
#include "CalibrationDatasetPanelEvents.hpp"
#include "CalibrationDatasetEntryWidget.hpp"
#include "CalibrationDatasetActions.hpp"


CalibrationDatasetPanel::CalibrationDatasetPanel(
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

void CalibrationDatasetPanel::SetUiState(UiState uiState)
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

        default:
            break;
    }
}

CalibrationDatasetPanel::UiState CalibrationDatasetPanel::GetUiState() const
{
    return m_uiState;
}

void CalibrationDatasetPanel::UnselectEntry()
{
    m_dataset->UnselectWidget();
}

bool CalibrationDatasetPanel::IsEntrySelected() const
{
    return m_dataset->GetSelectedEntryId().has_value();
}

std::optional<std::uint32_t> CalibrationDatasetPanel::GetSelectedEntry() const
{
    return m_dataset->GetSelectedEntryId();
}

bool CalibrationDatasetPanel::UpdateEntry(
    const DatasetEntryDTO& entryDTO,
    bool needAttention)
{
    const std::uint32_t entryId = entryDTO.GetMapId();

    std::shared_ptr<DatasetEntryWidget> widget = m_dataset->GetWidget(entryId);
    if (!widget)
        return false;

    RemoveEntryContribution(entryId);

    widget->Update(entryDTO);

    if (needAttention && entryId != m_attentionEntry)
    {
        if (m_attentionEntry) m_dataset->GetWidget(m_attentionEntry)->SetAttention(false);

        widget->SetAttention(true);

        m_attentionEntry = entryId;
    }

    AddEntryContribution(entryId);

    return true;
}

bool CalibrationDatasetPanel::AppendEntry(
    const DatasetEntryDTO& entryDTO,
    bool needAttention)
{
    const std::uint32_t entryId = entryDTO.GetMapId();

    if (m_dataset->GetWidget(entryId))
        return false;

    const bool appendSuccess = m_dataset->AppendEntry(
        std::make_shared<CalibrationDatasetEntryWidget>(m_dataset, entryDTO)
    );

    if (appendSuccess)
    {
        AddEntryContribution(entryId);

        if (needAttention)
        {
            if (m_attentionEntry) m_dataset->GetWidget(m_attentionEntry)->SetAttention(false);

            m_dataset->GetWidget(entryId)->SetAttention(true);

            m_attentionEntry = entryId;
        }
    }

    return appendSuccess;
}

void CalibrationDatasetPanel::SelectEntry(std::uint32_t id)
{
    m_dataset->SelectEntry(id);
}

void CalibrationDatasetPanel::RemoveEntry(std::uint32_t id)
{
    if (id == m_attentionEntry)
        m_attentionEntry = 0;

    RemoveEntryContribution(id);

    m_dataset->RemoveEntry(id);
}

void CalibrationDatasetPanel::RemoveAllEntries()
{
    m_dataset->RemoveAllWidgets();

    m_datasetStatus.Clear();

    m_attentionEntry = 0;

    DatasetUpdated();
}

/////////////////////////////////////////////

void CalibrationDatasetPanel::BuildUI()
{
    // Calibration Section
    wxStaticBoxSizer* calibBox = new wxStaticBoxSizer(wxVERTICAL, this, "Dataset");

    // Main Layout
    wxBoxSizer* mainSizer = new wxBoxSizer(wxVERTICAL);

    // Top Row: Controls
    wxBoxSizer* topControlsSizer = new wxBoxSizer(wxHORIZONTAL);

    m_actions = new CalibrationDatasetActions(this);
    m_actions->Bind(GUI_SEL_TOOLBAR_ACTION, &CalibrationDatasetPanel::OnDatasetAction, this);

    topControlsSizer->Add(m_actions, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);

    // Add stretcher to push calibrate button to the right
    topControlsSizer->AddStretchSpacer(1);

    // Calibrate Button
    m_calibrateBtn = new wxButton(this, wxID_ANY, "Calibrate");
    m_calibrateBtn->Bind(wxEVT_BUTTON, &CalibrationDatasetPanel::OnCalibrate, this);

    topControlsSizer->Add(m_calibrateBtn, 0, wxALIGN_CENTER_VERTICAL | wxALL, 0);

    // Bottom Row: Board List
    m_dataset = new DatasetEntryWidgetList(this, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE);

    // Combine Layouts
    mainSizer->Add(topControlsSizer, 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 0);
    mainSizer->Add(m_dataset, 1, wxEXPAND | wxALL, 0);

    calibBox->Add(mainSizer, 1, wxEXPAND | wxALL, 0);

    SetSizer(calibBox);
}

void CalibrationDatasetPanel::RemoveEntryContribution(std::uint32_t entryId)
{
    std::shared_ptr<DatasetEntryWidget> entry = m_dataset->GetWidget(entryId);

    if (!entry) return;

    if (m_datasetStatus.total > 0) --m_datasetStatus.total;
    m_datasetStatus.active.erase(entryId);

    if (entry->GetStatus() == DatasetEntryDTO::Status::DETECTED)
        if (m_datasetStatus.detected > 0) --m_datasetStatus.detected;

    switch (entry->GetEvaluationStatus())
    {
        case DatasetEntryDTO::EvaluationStatus::GOOD:
            if (m_datasetStatus.good > 0) --m_datasetStatus.good;
            break;

        case DatasetEntryDTO::EvaluationStatus::HAS_ISSUES:
            if (m_datasetStatus.haveIssues > 0) --m_datasetStatus.haveIssues;
            break;

        default:
            break;
    }

    DatasetUpdated();
}

void CalibrationDatasetPanel::AddEntryContribution(std::uint32_t entryId)
{
    std::shared_ptr<DatasetEntryWidget> entry = m_dataset->GetWidget(entryId);

    if (!entry) return;

    m_datasetStatus.total += 1;

    if (std::static_pointer_cast<CalibrationDatasetEntryWidget>(entry)->IsActive())
        m_datasetStatus.active.insert(entryId);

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

void CalibrationDatasetPanel::DatasetUpdated()
{
    UpdateCalibrateBtn();

    m_actions->SetCounts(m_datasetStatus.total, m_datasetStatus.haveIssues, m_datasetStatus.active.size());
}

void CalibrationDatasetPanel::IdleMode()
{
    UpdateCalibrateBtn();
}

void CalibrationDatasetPanel::BusyMode()
{
    UpdateCalibrateBtn();
}

void CalibrationDatasetPanel::UpdateCalibrateBtn()
{
    const bool enable = m_dataset->Count() > 0 && m_uiState == UiState::IDLE;

    if (m_calibrateBtn->IsEnabled() != enable)
        m_calibrateBtn->Enable(enable);
}

//
void CalibrationDatasetPanel::OnCalibrate(wxCommandEvent& event)
{
    // Let the parent know calibration is requested
    wxCommandEvent evt(GUI_START_CALIBRATION, GetId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}

//
void CalibrationDatasetPanel::OnDatasetAction(wxCommandEvent& event)
{
    CalibrationDatasetActions::Action action = static_cast<CalibrationDatasetActions::Action>(event.GetInt());

    std::vector<std::shared_ptr<DatasetEntryWidget>> widgets = m_dataset->GetAllWidgets();

    for (const auto& w : widgets)
    {
        std::shared_ptr<CalibrationDatasetEntryWidget> calibWidget = std::static_pointer_cast<CalibrationDatasetEntryWidget>(w);

        const bool wasActive = calibWidget->IsActive();

        switch (action)
        {
            case CalibrationDatasetActions::Action::INCLUDE_ALL:
                calibWidget->SetActive(true);

                if (!wasActive)
                    m_datasetStatus.active.insert(calibWidget->GetEntryId());

                break;

            case CalibrationDatasetActions::Action::EXCLUDE_ALL:
                calibWidget->SetActive(false);

                if (wasActive)
                    m_datasetStatus.active.erase(calibWidget->GetEntryId());

                break;

            case CalibrationDatasetActions::Action::INCLUDE_PROBLEMATIC:
                if (calibWidget->GetEvaluationStatus() ==
                    DatasetEntryDTO::EvaluationStatus::HAS_ISSUES)
                {
                    calibWidget->SetActive(true);

                    if (!wasActive)
                        m_datasetStatus.active.insert(calibWidget->GetEntryId());
                }

                break;

            case CalibrationDatasetActions::Action::EXCLUDE_PROBLEMATIC:
                if (calibWidget->GetEvaluationStatus() ==
                    DatasetEntryDTO::EvaluationStatus::HAS_ISSUES)
                {
                    calibWidget->SetActive(false);

                    if (wasActive)
                        m_datasetStatus.active.erase(calibWidget->GetEntryId());
                }

                break;

            case CalibrationDatasetActions::Action::INVERT:
                calibWidget->SetActive(!wasActive);

                if (wasActive)
                    m_datasetStatus.active.erase(calibWidget->GetEntryId());
                else
                    m_datasetStatus.active.insert(calibWidget->GetEntryId());

                break;
            }
    }

    DatasetUpdated();

    event.Skip();
}