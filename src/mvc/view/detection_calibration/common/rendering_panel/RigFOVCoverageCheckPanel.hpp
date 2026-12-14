#pragma once
#include "RenderingPanel.hpp"
#include <optional>
#include <cv/CvImage.hpp>


// Forward declarations
class RigFOVCoverageCheckDebug;
class GridImagePanel;
class wxListEvent;
class wxListCtrl;
class wxStaticText;


class RigFOVCoverageCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RigFOVCoverageCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~RigFOVCoverageCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(
        std::unordered_map<std::string, CvImage> fullImages,
        std::shared_ptr<RigFOVCoverageCheckDebug> debug
    );

    void SetFullImages(std::unordered_map<std::string, CvImage> fullImages);

    void SetDebug(std::shared_ptr<RigFOVCoverageCheckDebug> debug);

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    wxPanel* BuildDetailsPanel(wxWindow* parent);

    void Populate();

    void UpdateDetails(long row);

    void ClearDetails();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnListItemSelected(wxListEvent& event);

    void OnListItemDeselected(wxListEvent& event);

private:
    std::unordered_map<std::string, CvImage> m_fullImages;

    std::shared_ptr<RigFOVCoverageCheckDebug> m_debug;

    GridImagePanel* m_gridImagePanel;

    wxListCtrl* m_pairs;

    std::vector<wxString> m_rowKeys;

    wxStaticText* m_sharedFrameSets;

    wxStaticText* m_scoreA;

    wxStaticText* m_scoreB;
};