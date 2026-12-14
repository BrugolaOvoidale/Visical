#pragma once
#include "RenderingPanel.hpp"
#include <memory>
#include <string>
#include <vector>


// Forward declarations
class Board;
class TiltCheckDebug;
class wxListEvent;
class wxListCtrl;
class wxStaticText;
class ImagePanel;


class TiltCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    TiltCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~TiltCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(
        std::vector<std::shared_ptr<Board>> sequence,
        std::shared_ptr<TiltCheckDebug> debug
    );

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    wxPanel* BuildSummaryPanel(wxWindow* parent);

    wxPanel* BuildDetailsPanel(wxWindow* parent);

    void Populate();

    void UpdateSummary();

    void ClearSummary();

    void UpdateDetails(long row);

    void ClearDetails();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnListItemSelected(wxListEvent& event);

    void OnListItemDeselected(wxListEvent& event);

private:
    std::shared_ptr<TiltCheckDebug> m_debug;

    std::vector<std::shared_ptr<Board>> m_sequence;

    // Board list
    wxListCtrl* m_boards;

    // Summary
    wxStaticText* m_finalSlantScore;
    wxStaticText* m_finalPanScore;

    // Selected board details
    wxStaticText* m_slant;
    wxStaticText* m_pan;
    wxStaticText* m_pitch;
    wxStaticText* m_yaw ;
    wxStaticText* m_roll;
    ImagePanel* m_imagePanel;
};