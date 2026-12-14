#include "RigFOVCoverageCheckPanel.hpp"
#include <unordered_set>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <ImageConverter.hpp>
#include <cv/CvPainter.hpp>
#include <cv/CvContour.hpp>
#include <gui_elements/image_panel/GridImagePanel.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <gui_elements/image_panel/PixelEvent.hpp>
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckDebug.hpp>


static const wxString EMPTY_VALUE{ "--" };

static wxString CameraPairName(const RigFOVCoverageCheckDebug::PairCoverage& pair)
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

static std::optional<wxImage> CreateCoverageHeatmap(
    const RigFOVCoverageCheckDebug::PairCoverage::Entry& entry,
    const CvImage& fullImage)
{
    std::optional<CvRegion> borderMask = entry.coverage.debug.borderMask();

    if (!borderMask.has_value())
        return std::nullopt;

    CvImage debugImg = fullImage.toBGR();

    CvImage LUTHeatmap = entry.coverage.debug.heatmap().scaleImageMax().bitwiseNot();

    CvPainter().applyLUT(LUTHeatmap).overlay(debugImg, LUTHeatmap, borderMask);

    return ImageConverter::toWx(debugImg);
}

//////////////////////////////////////

RigFOVCoverageCheckPanel::RigFOVCoverageCheckPanel(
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

void RigFOVCoverageCheckPanel::SetData(
    std::unordered_map<std::string, CvImage> fullImages,
    std::shared_ptr<RigFOVCoverageCheckDebug> debug)
{
    m_fullImages = std::move(fullImages);

    m_debug = std::move(debug);

	Render();
}

void RigFOVCoverageCheckPanel::SetFullImages(std::unordered_map<std::string, CvImage> fullImages)
{
    m_fullImages = std::move(fullImages);

    Render();
}

void RigFOVCoverageCheckPanel::SetDebug(std::shared_ptr<RigFOVCoverageCheckDebug> debug)
{
    m_debug = std::move(debug);

    Render();
}

void RigFOVCoverageCheckPanel::ClearData()
{
    m_fullImages.clear();

    m_debug.reset();

    Render();
}

void RigFOVCoverageCheckPanel::Render()
{
    Populate();
}

//////////////////////////////////////

void RigFOVCoverageCheckPanel::BuildUI()
{
    wxScrolledWindow* scrolledWin = new wxScrolledWindow(this);
    scrolledWin->SetScrollRate(10, 10);

    wxBoxSizer* vBoxScrolled = new wxBoxSizer(wxVERTICAL);

    // Pairs
    {
        wxStaticBoxSizer* pairBox = new wxStaticBoxSizer(wxVERTICAL, scrolledWin, "Camera pairs");

        m_pairs = new wxListCtrl(
            scrolledWin,
            wxID_ANY,
            wxDefaultPosition,
            wxDefaultSize,
            wxLC_REPORT | wxLC_SINGLE_SEL | wxLC_HRULES |
            wxLC_VRULES
        );

        m_pairs->AppendColumn("Camera pair", wxLIST_FORMAT_LEFT, 200);
        m_pairs->AppendColumn("Status", wxLIST_FORMAT_LEFT, 200);
        m_pairs->AppendColumn("Score", wxLIST_FORMAT_RIGHT, 200);

        m_pairs->Bind(wxEVT_LIST_ITEM_SELECTED, &RigFOVCoverageCheckPanel::OnListItemSelected, this);
        m_pairs->Bind(wxEVT_LIST_ITEM_DESELECTED, &RigFOVCoverageCheckPanel::OnListItemDeselected, this);

        pairBox->Add(m_pairs, 1, wxEXPAND | wxALL, 0);

        vBoxScrolled->Add(pairBox, 0, wxEXPAND | wxLEFT | wxRIGHT, 0);
    }


    // Details
    {
        wxStaticBoxSizer* detailBox = new wxStaticBoxSizer(wxVERTICAL, scrolledWin, "Selected pair details");

        wxPanel* detailsPanel = BuildDetailsPanel(scrolledWin);

        detailBox->Add(detailsPanel, 1, wxEXPAND | wxALL, 0);

        vBoxScrolled->Add(detailBox, 1, wxEXPAND | wxALL, 0);
    }


    scrolledWin->SetSizer(vBoxScrolled);
    scrolledWin->FitInside();


    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);
    vBox->Add(scrolledWin, 1, wxEXPAND | wxALL, 0);
    SetSizer(vBox);
}

wxPanel* RigFOVCoverageCheckPanel::BuildDetailsPanel(wxWindow* parent)
{
    wxPanel* panel = new wxPanel(parent);

    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    {
        wxBoxSizer* valuesBox = new wxBoxSizer(wxVERTICAL);

        valuesBox->Add(
            CreateDetailRow(panel, "Shared frame-sets", m_sharedFrameSets),
            1,
            wxEXPAND | wxALL,
            0
        );

        valuesBox->Add(
            CreateDetailRow(panel, "Camera A coverage score", m_scoreA),
            1,
            wxEXPAND | wxALL,
            0
        );

        valuesBox->Add(
            CreateDetailRow(panel, "Camera B coverage score", m_scoreB),
            1,
            wxEXPAND | wxALL,
            0
        );

        vBox->Add(valuesBox, 0, wxEXPAND | wxALL, 0);
    }


    {
        m_gridImagePanel = new GridImagePanel(panel);
        m_gridImagePanel->SetMinSize(FromDIP(wxSize(-1, 800)));

        vBox->Add(m_gridImagePanel, 1, wxEXPAND | wxALL, 0);
    }

    panel->SetSizer(vBox);

    return panel;
}

void RigFOVCoverageCheckPanel::Populate()
{
    if (!m_debug)
    {
        m_pairs->DeleteAllItems();
        m_rowKeys.clear();
        ClearDetails();
        return;
    }

    const std::vector<RigFOVCoverageCheckDebug::PairCoverage>& pairs = m_debug->pairs();
    const size_t count = pairs.size();

    // Remember the selected pair by key.
    std::string selectedKey;
    const long oldSelection = m_pairs->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (oldSelection != -1 && static_cast<size_t>(oldSelection) < m_rowKeys.size())
        selectedKey = m_rowKeys[static_cast<size_t>(oldSelection)];

    // New keys, in display order.
    std::vector<wxString> newKeys;
    newKeys.reserve(count);
    std::unordered_set<wxString> newKeySet;
    for (const auto& p : pairs)
    {
        newKeys.push_back(CameraPairName(p));
        newKeySet.insert(newKeys.back());
    }

    m_pairs->Freeze();

    // 1) Remove rows whose pair no longer exists (iterate backwards).
    for (long r = static_cast<long>(m_rowKeys.size()) - 1; r >= 0; --r)
    {
        if (newKeySet.find(m_rowKeys[r]) == newKeySet.end())
        {
            m_pairs->DeleteItem(r);
            m_rowKeys.erase(m_rowKeys.begin() + r);
        }
    }

    // 2) Update existing rows in place / insert new ones, following pairs() order.
    auto setCells = [this](long row, const RigFOVCoverageCheckDebug::PairCoverage& p)
        {
            auto setIfChanged = [this, row](int col, const wxString& text)
                {
                    if (m_pairs->GetItemText(row, col) != text)
                        m_pairs->SetItem(row, col, text);
                };
            setIfChanged(0, CameraPairName(p));
            setIfChanged(1, p.status);
            setIfChanged(2, wxString::Format("%.2f", p.score));
        };

    for (size_t i = 0; i < count; ++i)
    {
        if (i < m_rowKeys.size() && m_rowKeys[i] == newKeys[i])
        {
            setCells(static_cast<long>(i), pairs[i]);          // existing row
        }
        else
        {
            const long row = m_pairs->InsertItem(static_cast<long>(i), CameraPairName(pairs[i]));
            m_rowKeys.insert(m_rowKeys.begin() + i, newKeys[i]);
            setCells(row, pairs[i]);                            // new row
        }
    }

    // 3) Anything left past 'count' is stale (reordered duplicates).
    for (long r = static_cast<long>(m_rowKeys.size()) - 1; r >= static_cast<long>(count); --r)
    {
        m_pairs->DeleteItem(r);
        m_rowKeys.pop_back();
    }

    m_pairs->Thaw();

    // Restore selection by key.
    long restoredRow = wxNOT_FOUND;
    if (!selectedKey.empty())
    {
        for (size_t i = 0; i < count; ++i)
            if (newKeys[i] == selectedKey) { restoredRow = static_cast<long>(i); break; }
    }

    if (restoredRow != wxNOT_FOUND)
    {
        // Only touch selection if it isn't already correct (avoids spurious events/flicker).
        if (m_pairs->GetItemState(restoredRow, wxLIST_STATE_SELECTED) == 0)
        {
            m_pairs->SetItemState(
                restoredRow,
                wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED,
                wxLIST_STATE_SELECTED | wxLIST_STATE_FOCUSED
            );
        }

        UpdateDetails(restoredRow);
    }
    else
    {
        ClearDetails();
    }

    Layout();
}

void RigFOVCoverageCheckPanel::UpdateDetails(long row)
{
    if (!m_debug)
    {
        ClearDetails();

        return;
    }

    const std::vector<RigFOVCoverageCheckDebug::PairCoverage>& pairs = m_debug->pairs();

    if (row < 0 || static_cast<size_t>(row) >= pairs.size())
    {
        ClearDetails();

        return;
    }

    const RigFOVCoverageCheckDebug::PairCoverage& pair = pairs[static_cast<size_t>(row)];

    {
        m_sharedFrameSets->SetLabel(
            wxString::Format("%zu", pair.sharedFrameSets)
        );

        m_scoreA->SetLabel(
            wxString::Format("%.2f", pair.A.coverage.score)
        );

        m_scoreB->SetLabel(
            wxString::Format("%.2f", pair.B.coverage.score)
        );
    }

    {
        if (!m_gridImagePanel->GetImageDisplay(pair.A.cameraId))
        {
            m_gridImagePanel->AddImageDisplay(pair.A.cameraId);
        }
        if (!m_gridImagePanel->GetImageDisplay(pair.B.cameraId))
        {
            m_gridImagePanel->AddImageDisplay(pair.B.cameraId);
        }

        std::unordered_map<wxString, ImagePanel*> allDisplays = m_gridImagePanel->GetAllImageDisplays();
        for (const auto& [camId, display] : allDisplays)
        {
            if (camId == pair.A.cameraId || camId == pair.B.cameraId)
            {
                const RigFOVCoverageCheckDebug::PairCoverage::Entry& camera = (camId == pair.A.cameraId) ? pair.A : pair.B;

                std::optional<wxImage> heatmap = CreateCoverageHeatmap(camera, m_fullImages.at(camera.cameraId));

                if (heatmap.has_value())
                {
                    display->SetImage(*heatmap);
                }
                else
                {
                    display->ClearDisplay();
                }
            }
            else
            {
                m_gridImagePanel->RemoveImageDisplay(camId);
            }
        }
    }

    Layout();
}

void RigFOVCoverageCheckPanel::ClearDetails()
{

    m_sharedFrameSets->SetLabel(EMPTY_VALUE);

    m_scoreA->SetLabel(EMPTY_VALUE);

    m_scoreB->SetLabel(EMPTY_VALUE);

    m_gridImagePanel->RemoveAllImageDisplay();

    Layout();
}

void RigFOVCoverageCheckPanel::OnListItemSelected(wxListEvent& event)
{
    UpdateDetails(event.GetIndex());
}

void RigFOVCoverageCheckPanel::OnListItemDeselected(wxListEvent& event)
{
    ClearDetails();
}