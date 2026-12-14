#include "PoseDiversityCheckPanel.hpp"
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/listctrl.h>
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckDebug.hpp>


static const wxString EMPTY_VALUE{ "--" };

static wxString CameraPairName(
    const PoseDiversityCheckDebug::PairTilt& pair)
{
    return wxString::Format(
        "%s  <->  %s",
        pair.A.cameraId,
        pair.B.cameraId
    );
}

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

static wxString FormatAxis(const cv::Vec3d& axis)
{
    return wxString::Format(
        "(%s, %s, %s)",
        wxString::Format("%.3f", axis[0]),
        wxString::Format("%.3f", axis[1]),
        wxString::Format("%.3f", axis[2])
    );
}

//////////////////////////////////////

PoseDiversityCheckPanel::PoseDiversityCheckPanel(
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

void PoseDiversityCheckPanel::SetData(std::shared_ptr<PoseDiversityCheckDebug> debug)
{
    m_debug = std::move(debug);

	Render();
}

void PoseDiversityCheckPanel::ClearData()
{
    m_debug.reset();

    Render();
}

void PoseDiversityCheckPanel::Render()
{
    Populate();
}

//////////////////////////////////////

void PoseDiversityCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    wxStaticBoxSizer* pairBox = new wxStaticBoxSizer(wxVERTICAL, this, "Camera pairs");

    m_pairs = new wxListCtrl(
        this,
        wxID_ANY,
        wxDefaultPosition,
        wxDefaultSize,
        wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES |
        wxLC_VRULES
    );

    m_pairs->AppendColumn("Camera pair", wxLIST_FORMAT_LEFT, 200);
    m_pairs->AppendColumn("Status", wxLIST_FORMAT_LEFT, 200);
    m_pairs->AppendColumn("Score", wxLIST_FORMAT_RIGHT, 200);

    pairBox->Add(m_pairs, 1, wxEXPAND | wxALL, 0);

    vBox->Add(pairBox, 1, wxEXPAND | wxLEFT | wxRIGHT, 0);


    wxStaticBoxSizer* detailBox = new wxStaticBoxSizer(wxVERTICAL, this, "Selected pair details");

    wxPanel* detailsPanel = BuildDetailsPanel();

    detailBox->Add(detailsPanel, 1, wxEXPAND | wxALL, 0);

    vBox->Add(detailBox, 0, wxEXPAND | wxALL, 0);


    SetSizer(vBox);

    m_pairs->Bind(wxEVT_LIST_ITEM_SELECTED, &PoseDiversityCheckPanel::OnListItemSelected, this);

    m_pairs->Bind(wxEVT_LIST_ITEM_DESELECTED, &PoseDiversityCheckPanel::OnListItemDeselected, this);
}

wxPanel* PoseDiversityCheckPanel::BuildDetailsPanel()
{
    wxPanel* panel = new wxPanel(this);

    wxBoxSizer* vBox= new wxBoxSizer(wxVERTICAL);

    vBox->Add(
        CreateDetailRow(panel, "Shared frame-sets", m_sharedFrameSets),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Usable frame-sets", m_usableFrameSets),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Camera A median tilt", m_medianTiltA),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Camera B median tilt", m_medianTiltB),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Minor spread", m_minorSpread),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Minor spread", m_majorSpread),
        1,
        wxEXPAND | wxALL,
        0
    );

    vBox->Add(
        CreateDetailRow(panel, "Major axis", m_majorAxis),
        1,
        wxEXPAND | wxALL,
        0
    );

    panel->SetSizer(vBox);

    return panel;
}

void PoseDiversityCheckPanel::Populate()
{
    if (!m_debug)
    {
        m_pairs->DeleteAllItems();

        ClearDetails();

        return;
    }

    const std::vector<PoseDiversityCheckDebug::PairTilt>& pairs = m_debug->pairs();

    // Remember the selected pair before rebuilding the list.
    std::string selectedA;
    std::string selectedB;
    bool hadSelection = false;

    const long oldSelection = m_pairs->GetNextItem(
        -1,
        wxLIST_NEXT_ALL,
        wxLIST_STATE_SELECTED);

    if (oldSelection != -1 &&
        static_cast<size_t>(oldSelection) < pairs.size())
    {
        const auto& selected = pairs[static_cast<size_t>(oldSelection)];
        selectedA = selected.A.cameraId;
        selectedB = selected.B.cameraId;
        hadSelection = true;
    }

    m_pairs->DeleteAllItems();

    const size_t count = pairs.size();

    long restoredRow = wxNOT_FOUND;
    for (size_t i = 0; i < count; ++i)
    {
        const PoseDiversityCheckDebug::PairTilt& pair = pairs[i];

        const long row = m_pairs->InsertItem(
            static_cast<long>(i),
            CameraPairName(pair)
        );

        m_pairs->SetItem(row, 1,
            pair.status
        );

        m_pairs->SetItem(row, 2,
            wxString::Format("%.2f", pair.score)
        );

        // Restore selection using camera Ids
        if (hadSelection &&
            pair.A.cameraId == selectedA &&
            pair.B.cameraId == selectedB)
        {
            restoredRow = row;
        }
    }

    if (restoredRow != wxNOT_FOUND)
    {
        m_pairs->SetItemState(
            restoredRow,
            wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
            wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED
        );

        UpdateDetails(restoredRow);
    }
    else
    {
        ClearDetails();
    }

    Layout();
}

void PoseDiversityCheckPanel::UpdateDetails(long row)
{
    if (!m_debug)
    {
        ClearDetails();

        return;
    }

    const std::vector<PoseDiversityCheckDebug::PairTilt>& pairs = m_debug->pairs();

    if (row < 0 || static_cast<size_t>(row) >= pairs.size())
    {
        ClearDetails();

        return;
    }

    const PoseDiversityCheckDebug::PairTilt& pair = pairs[static_cast<size_t>(row)];

    m_sharedFrameSets->SetLabel(
        wxString::Format("%zu", pair.sharedFrameSets)
    );

    m_usableFrameSets->SetLabel(
        wxString::Format("%zu", pair.usableFrameSets)
    );

    m_medianTiltA->SetLabel(
        wxString::Format("%.2f°", pair.A.medianTiltDeg)
    );

    m_medianTiltB->SetLabel(
        wxString::Format("%.2f°", pair.B.medianTiltDeg)
    );

    m_minorSpread->SetLabel(
        wxString::Format("%.2f", pair.minorSpread)
    );

    m_majorSpread->SetLabel(
        wxString::Format("%.2f", pair.majorSpread)
    );

    m_majorAxis->SetLabel(
        FormatAxis(pair.majorAxis)
    );

    Layout();
}

void PoseDiversityCheckPanel::ClearDetails()
{

    m_sharedFrameSets->SetLabel(EMPTY_VALUE);

    m_usableFrameSets->SetLabel(EMPTY_VALUE);

    m_medianTiltA->SetLabel(EMPTY_VALUE);

    m_medianTiltB->SetLabel(EMPTY_VALUE);

    m_minorSpread->SetLabel(EMPTY_VALUE);

    m_majorSpread->SetLabel(EMPTY_VALUE);

    m_majorAxis->SetLabel(EMPTY_VALUE);

    Layout();
}

void PoseDiversityCheckPanel::OnListItemSelected(wxListEvent& event)
{
    UpdateDetails(event.GetIndex());
}

void PoseDiversityCheckPanel::OnListItemDeselected(wxListEvent& event)
{
    ClearDetails();
}
