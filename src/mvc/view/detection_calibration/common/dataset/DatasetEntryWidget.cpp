#include "DatasetEntryWidget.hpp"
#include <inttypes.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <gui_elements/persistent_tooltip/PersistentToolTip.hpp>
#include "DatasetEntryWidgetEvents.hpp"


static const wxString ATTENTION{ wxT("◄") };
static const wxString DETECTED{ "DETECTED" };
static const wxString NOT_DETECTED{ "NOT DETECTED" };
static const wxString POSE_NOT_SOLVED{ "POSE NOT SOLVED" };
static const wxString EVAL_ISSUE{ "EVALUATION ISSUE" };
static const wxString NOT_EVAL{ "NOT EVALUATED" };

/////////////////////////////////////////////////////

DatasetEntryWidget::DatasetEntryWidget(
    wxWindow* parent,
    const DatasetEntryDTO& entryDTO)
    : BaseWidget(parent, true),
    m_entryId(entryDTO.GetMapId())
{
    Update(entryDTO);
}

//////////////////////////////////////////////////////////////////////////

void DatasetEntryWidget::Update(const DatasetEntryDTO& entryDTO)
{
    SetNote(entryDTO.GetNote());

    SetStatus(entryDTO.GetStatus(), entryDTO.GetEvaluationCode());

    UpdateMetadata(entryDTO.GetMetadata());
}

std::uint32_t DatasetEntryWidget::GetEntryId() const
{
    return m_entryId;
}

void DatasetEntryWidget::SetNote(const wxString& newNote)
{
    if (m_note == newNote)
        return;

    m_note = newNote;

    if (IsInitialized())
        DoSetNote();
}

void DatasetEntryWidget::SetStatus(
    DatasetEntryDTO::Status entryStatus,
    DatasetEntryDTO::EvaluationStatus evalStatus)
{
    if (m_entryStatus == entryStatus && m_evalStatus == evalStatus)
        return;

    m_entryStatus = entryStatus;
    m_evalStatus = evalStatus;

    if (IsInitialized())
        DoSetStatus();
}

DatasetEntryDTO::Status DatasetEntryWidget::GetStatus() const
{
    return m_entryStatus;
}

DatasetEntryDTO::EvaluationStatus DatasetEntryWidget::GetEvaluationStatus() const
{
    return m_evalStatus;
}

void DatasetEntryWidget::SetAttention(bool needAttention)
{
    if (m_hasAttention == needAttention)
        return;

    m_hasAttention = needAttention;

    if (IsInitialized())
        DoSetAttention();
}

bool DatasetEntryWidget::NeedAttention() const
{
    return m_hasAttention;
}

//////////////////////////////////////////////////////////////////////////

wxPanel* DatasetEntryWidget::CreateHeader()
{
    // Header row
    wxPanel* header = new wxPanel(m_widgetPanel);
    m_headerSizer = new wxBoxSizer(wxHORIZONTAL);


    wxStaticText* idText = new wxStaticText(
        header,
        wxID_ANY,
        "Id: " + wxString::Format("%" PRIu32, GetEntryId())
    );

    wxSize entryIdSize = idText->GetTextExtent("Id: xxxxxx");
    idText->SetMinSize(entryIdSize);
    idText->SetMaxSize(entryIdSize);

    BindSelectable(idText);
    m_headerSizer->Add(idText, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

    m_noteItem = new wxStaticText(
        header,
        wxID_ANY,
        wxEmptyString,
        wxDefaultPosition,
        wxSize(200, -1), // Width limits it
        wxST_ELLIPSIZE_MIDDLE // Ellipsize at the midlle
    );
    BindSelectable(m_noteItem);
    m_headerSizer->Add(m_noteItem, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

    m_detectionStatus = new wxStaticText(header, wxID_ANY, wxEmptyString);
    BindSelectable(m_detectionStatus);
    m_headerSizer->Add(m_detectionStatus, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

    m_evaluationStatus = new wxStaticText(header, wxID_ANY, wxEmptyString);
    BindSelectable(m_evaluationStatus);
    m_headerSizer->Add(m_evaluationStatus, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 10);

    m_headerSizer->AddStretchSpacer(1);  // Pushes the next item to the right


    m_attentionText = new wxStaticText(header, wxID_ANY, ATTENTION);
    m_attentionText->SetToolTip("Last processed entry");
    m_attentionText->Hide();
    BindSelectable(m_attentionText);
    m_headerSizer->Add(m_attentionText, 0, wxALIGN_CENTER_VERTICAL);

    header->SetSizer(m_headerSizer);

    return header;
}

void DatasetEntryWidget::InitializeImpl()
{
    DoSetNote();

    DoSetStatus();

    DoSetAttention();
}

void DatasetEntryWidget::SetDescriptionImpl()
{
}

void DatasetEntryWidget::DoSetNote()
{
    m_noteItem->SetLabel(m_note);

    if (m_note.IsEmpty())
        PersistentToolTip::RemoveToolTip(m_noteItem);
    else
        PersistentToolTip::SetToolTip(m_noteItem, m_note);
}

void DatasetEntryWidget::DoSetStatus()
{
    // Detection label

    switch (m_entryStatus)
    {
        case DatasetEntryDTO::Status::NONE:
            m_detectionStatus->SetLabel(wxEmptyString);
            break;

        case DatasetEntryDTO::Status::DETECTED:
            m_detectionStatus->SetLabel(DETECTED);
            break;

        case DatasetEntryDTO::Status::NOT_DETECTED:
            m_detectionStatus->SetLabel(NOT_DETECTED);
            break;

        case DatasetEntryDTO::Status::POSE_NOT_SOLVED:
            m_detectionStatus->SetLabel(POSE_NOT_SOLVED);
            break;
    }

    // Evaluation label

    switch (m_evalStatus)
    {
        case DatasetEntryDTO::EvaluationStatus::NONE:
        case DatasetEntryDTO::EvaluationStatus::GOOD:
            m_evaluationStatus->SetLabel(wxEmptyString);
            break;

        case DatasetEntryDTO::EvaluationStatus::HAS_ISSUES:
            m_evaluationStatus->SetLabel(EVAL_ISSUE);
            break;

        case DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED:
            m_evaluationStatus->SetLabel(NOT_EVAL);
            break;
    }

    // Colour logic

    wxColour colour = BaseWidget::DEFAULT_GRAY;

    // Detection errors dominate
    if (m_entryStatus == DatasetEntryDTO::Status::NOT_DETECTED ||
        m_entryStatus == DatasetEntryDTO::Status::POSE_NOT_SOLVED)
    {
        colour = BaseWidget::HIGHLIGHT_RED;
    }
    // Evaluation issues next
    else if (m_evalStatus == DatasetEntryDTO::EvaluationStatus::HAS_ISSUES)
    {
        colour = BaseWidget::HIGHLIGHT_YELLOW;
    }
    // Successful detection last
    else if (m_evalStatus == DatasetEntryDTO::EvaluationStatus::GOOD ||
        m_entryStatus == DatasetEntryDTO::Status::DETECTED)
    {
        colour = BaseWidget::HIGHLIGHT_GREEN;
    }

    SetColour(colour);
}

void DatasetEntryWidget::DoSetAttention()
{
	m_attentionText->Show(m_hasAttention);

    m_widgetPanel->Layout();
}

void DatasetEntryWidget::WidgetClickImpl(const wxMouseEvent& event)
{
    // Let the parent know this entry was clicked
    DatasetEntryEvent evt(GUI_ENTRY_CLICK, m_widgetPanel->GetId());
    evt.SetClientData(wxUIntToPtr(GetWidgetId()));
    evt.SetEntryId(GetEntryId());

    // Send it to parent
    ProcessEvent(evt);         // sends to this and upwards
}