#include "TiltCheckPanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <ImageConverter.hpp>
#include <calibration/Board.hpp>
#include <calibration/BoardRenderer.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <mvc/model/detection_calibration/common/plugins/TiltCheck/TiltCheckDebug.hpp>


static const wxString EMPTY_VALUE{ "--" };

enum BoardColumn
{
    COL_BOARD = 0,
    COL_STATUS,
    COL_SLANT_SCORE,
    COL_PAN_SCORE
};

enum SortedScoreColumn
{
    SCORE_COL_RANK = 0,
    SCORE_COL_SLANT,
    SCORE_COL_PAN
};

static wxSizer* CreateDetailRow(
    wxWindow* parent,
    const wxString& label,
    wxStaticText*& value)
{
    wxBoxSizer* row = new wxBoxSizer(wxHORIZONTAL);

    wxStaticText* caption = new wxStaticText(parent, wxID_ANY, label + ":");

    value = new wxStaticText(parent, wxID_ANY, EMPTY_VALUE);

    row->Add(caption, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, 0);

    row->AddStretchSpacer(1);

    row->Add(value, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 0);

    return row;
}

static wxString StatusText(const TiltCheckDebug::BoardEntry& e)
{
    switch (e.status)
    {
        case TiltCheckDebug::BoardEntry::BoardStatus::OK:
            return "Pose solved";

        case TiltCheckDebug::BoardEntry::BoardStatus::NO_POSE:
            return "Pose not solved";

        case TiltCheckDebug::BoardEntry::BoardStatus::DUPLICATED:
            return e.duplicateOf
                ? wxString::Format("Duplicate of board %zu", *e.duplicateOf)
                : wxString("Duplicate");
    }
    return EMPTY_VALUE;
}

//////////////////////////////////////

TiltCheckPanel::TiltCheckPanel(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : RenderingPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

//////////////////////////////////////

void TiltCheckPanel::SetData(
    std::vector<std::shared_ptr<Board>> sequence,
    std::shared_ptr<TiltCheckDebug> debug)
{
    m_sequence = std::move(sequence);

    m_debug = std::move(debug);

    Render();
}

void TiltCheckPanel::ClearData()
{
    m_debug.reset();

    Render();
}

void TiltCheckPanel::Render()
{
    Populate();
}

//////////////////////////////////////

void TiltCheckPanel::BuildUI()
{
    wxScrolledWindow* scrolledWin = new wxScrolledWindow(this);
    scrolledWin->SetScrollRate(10, 10);

    wxBoxSizer* vBoxScrolled = new wxBoxSizer(wxVERTICAL);

    // Summary
    {
        wxStaticBoxSizer* summaryBox = new wxStaticBoxSizer(wxVERTICAL, scrolledWin, "Tilt check summary");

        summaryBox->Add(BuildSummaryPanel(scrolledWin), 0, wxEXPAND | wxALL, 0);

        vBoxScrolled->Add(summaryBox, 0, wxEXPAND | wxLEFT | wxRIGHT, 0);
    }

    // Board list
    {
        wxStaticBoxSizer* boardsBox = new wxStaticBoxSizer(wxVERTICAL, scrolledWin, "Boards");

        m_boards = new wxListCtrl(
            scrolledWin,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES | wxLC_VRULES
        );

        m_boards->AppendColumn("Board index", wxLIST_FORMAT_LEFT, 120);
        m_boards->AppendColumn("Status", wxLIST_FORMAT_LEFT, 160);
        m_boards->AppendColumn("Slant score", wxLIST_FORMAT_RIGHT, 120);
        m_boards->AppendColumn("Pan score", wxLIST_FORMAT_RIGHT, 120);

        m_boards->SetMinSize(wxSize(-1, 200));

        boardsBox->Add(m_boards, 1, wxEXPAND | wxALL, 0);

        vBoxScrolled->Add(boardsBox, 0, wxEXPAND | wxLEFT | wxRIGHT, 0);
    }

    // Selected board details
    {
        wxStaticBoxSizer* detailBox = new wxStaticBoxSizer(wxVERTICAL, scrolledWin, "Selected board details");

        detailBox->Add(BuildDetailsPanel(scrolledWin), 1, wxEXPAND | wxALL, 0);

        vBoxScrolled->Add(detailBox, 1, wxEXPAND | wxALL, 0);
    }

    scrolledWin->SetSizer(vBoxScrolled);
    scrolledWin->FitInside();

    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);
    vBox->Add(scrolledWin, 1, wxEXPAND | wxALL, 0);
    SetSizer(vBox);

    m_boards->Bind(wxEVT_LIST_ITEM_SELECTED, &TiltCheckPanel::OnListItemSelected, this);

    m_boards->Bind(wxEVT_LIST_ITEM_DESELECTED, &TiltCheckPanel::OnListItemDeselected, this);
}

wxPanel* TiltCheckPanel::BuildSummaryPanel(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent);

    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    vBox->Add(CreateDetailRow(panel, "Final slant score", m_finalSlantScore), 0, wxEXPAND | wxALL, 0);

    vBox->Add(CreateDetailRow(panel, "Final pan score", m_finalPanScore), 0, wxEXPAND | wxALL, 0);

    panel->SetSizer(vBox);

    return panel;
}

wxPanel* TiltCheckPanel::BuildDetailsPanel(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent);

    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    {
        wxBoxSizer* valuesBox = new wxBoxSizer(wxVERTICAL);

        valuesBox->Add(CreateDetailRow(panel, "Slant (normalized)", m_slant), 1, wxEXPAND | wxALL, 0);

        valuesBox->Add(CreateDetailRow(panel, "Pan (normalized)", m_pan), 1, wxEXPAND | wxALL, 0);

        valuesBox->Add(CreateDetailRow(panel, "Pitch", m_pitch), 1, wxEXPAND | wxALL, 0);

        valuesBox->Add(CreateDetailRow(panel, "Yaw", m_yaw), 1, wxEXPAND | wxALL, 0);

        valuesBox->Add(CreateDetailRow(panel, "Roll (not used for score)", m_roll), 1, wxEXPAND | wxALL, 0);

        vBox->Add(valuesBox, 0, wxEXPAND | wxALL, 0);
    }


    {
        m_imagePanel = new ImagePanel(panel, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_DOUBLE);
        m_imagePanel->SetMinSize(FromDIP(wxSize(-1, 400)));

        m_imagePanel->SetBackgroundColour(*wxWHITE);

        vBox->Add(m_imagePanel, 1, wxEXPAND | wxALL, 0);
    }


    panel->SetSizer(vBox);

    return panel;
}

void TiltCheckPanel::Populate()
{
    if (!m_debug)
    {
        m_boards->DeleteAllItems();
        ClearSummary();
        ClearDetails();
        return;
    }

    const std::vector<TiltCheckDebug::BoardEntry>& entries = m_debug->entries();
    const long count = static_cast<long>(entries.size());

    // Remember the selected board (rows map 1:1 to entries()).
    const long oldSelection = m_boards->GetNextItem(wxNOT_FOUND, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);

    m_boards->Freeze();

    // Remove stale rows.
    while (m_boards->GetItemCount() > count)
        m_boards->DeleteItem(m_boards->GetItemCount() - 1);

    // Update existing rows in place / insert new ones.
    for (long i = 0; i < count; ++i)
    {
        if (i >= m_boards->GetItemCount())
        {
            m_boards->InsertItem(
                i,
                wxString::Format("%ld", i)
            );
        }

        const TiltCheckDebug::BoardEntry& e = entries[static_cast<size_t>(i)];
        const bool ok = e.status == TiltCheckDebug::BoardEntry::BoardStatus::OK;

        auto setIfChanged = [this, i](int col, const wxString& text)
            {
                if (m_boards->GetItemText(i, col) != text)
                    m_boards->SetItem(i, col, text);
            };

        setIfChanged(COL_STATUS, StatusText(e));
        setIfChanged(COL_SLANT_SCORE, ok ? wxString::Format("%.2f", e.pose->slantScore()) : EMPTY_VALUE);
        setIfChanged(COL_PAN_SCORE, ok ? wxString::Format("%.2f", e.pose->panScore()) : EMPTY_VALUE);
    }

    m_boards->Thaw();

    UpdateSummary();

    // Restore selection.
    const long rowToSelect = oldSelection < count ?
        oldSelection :
        wxNOT_FOUND;

    if (rowToSelect != wxNOT_FOUND)
    {
        // Only touch selection if it isn't already correct (avoids spurious events/flicker).
        if (m_boards->GetItemState(rowToSelect, wxLIST_STATE_SELECTED) == 0)
        {
            m_boards->SetItemState(
                rowToSelect,
                wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED
            );
        }

        UpdateDetails(rowToSelect);
    }
    else
    {
        ClearDetails();
    }

    Layout();
}

void TiltCheckPanel::UpdateSummary()
{
    if (!m_debug)
    {
        ClearSummary();
        return;
    }

    m_finalSlantScore->SetLabel(
        wxString::Format("%.2f", m_debug->slantScore())
    );

    m_finalPanScore->SetLabel(
        wxString::Format("%.2f", m_debug->panScore())
    );

    Layout();
}

void TiltCheckPanel::ClearSummary()
{
    m_finalSlantScore->SetLabel(EMPTY_VALUE);

    m_finalPanScore->SetLabel(EMPTY_VALUE);

    Layout();
}

void TiltCheckPanel::UpdateDetails(long row)
{
    if (!m_debug)
    {
        ClearDetails();
        return;
    }

    const size_t boardIdx = static_cast<size_t>(row);
    const std::vector<TiltCheckDebug::BoardEntry>& entries = m_debug->entries();

    if (row < 0 || boardIdx >= entries.size())
    {
        ClearDetails();
        return;
    }

    const std::optional<TiltCheckDebug::BoardPose>& pose = entries[boardIdx].pose;

    if (!pose.has_value())
    {
        ClearDetails();

        return;
    }


    m_slant->SetLabel(wxString::Format("%.2f", pose->slant()));
    m_pan->SetLabel(wxString::Format("%.2f", pose->pan()));

    m_pitch->SetLabel(wxString::Format("%.2f°", pose->pitchDeg()));
    m_yaw->SetLabel(wxString::Format("%.2f°", pose->yawDeg()));
    m_roll->SetLabel(wxString::Format("%.2f°", pose->rollDeg()));

    
    if (boardIdx < m_sequence.size())
    {
        m_imagePanel->SetImage(ImageConverter::toWx(
            BoardRenderer::render(*m_sequence.at(boardIdx))
        ));
    }
    else
    {
        m_imagePanel->ClearDisplay();
    }

    Layout();
}

void TiltCheckPanel::ClearDetails()
{
    m_slant->SetLabel(EMPTY_VALUE);
    m_pan->SetLabel(EMPTY_VALUE);
    m_pitch->SetLabel(EMPTY_VALUE);
    m_yaw->SetLabel(EMPTY_VALUE);
    m_roll->SetLabel(EMPTY_VALUE);
    m_imagePanel->ClearDisplay();

    Layout();
}

void TiltCheckPanel::OnListItemSelected(wxListEvent& event)
{
    UpdateDetails(event.GetIndex());
}

void TiltCheckPanel::OnListItemDeselected(wxListEvent& event)
{
    ClearDetails();
}