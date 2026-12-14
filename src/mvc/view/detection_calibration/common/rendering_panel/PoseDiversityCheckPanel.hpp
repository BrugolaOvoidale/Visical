#pragma once
#include "RenderingPanel.hpp"
#include <optional>
#include <cv/CvImage.hpp>


// Forward declarations
class PoseDiversityCheckDebug;
class wxListEvent;
class wxListCtrl;
class wxStaticText;


class PoseDiversityCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    PoseDiversityCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~PoseDiversityCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(std::shared_ptr<PoseDiversityCheckDebug> debug);

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    wxPanel* BuildDetailsPanel();

    void Populate();

    void UpdateDetails(long row);

    void ClearDetails();


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnListItemSelected(wxListEvent& event);

    void OnListItemDeselected(wxListEvent& event);

private:
    std::shared_ptr<PoseDiversityCheckDebug> m_debug;

    wxListCtrl* m_pairs;

    wxStaticText* m_sharedFrameSets;

    wxStaticText* m_usableFrameSets;

    wxStaticText* m_medianTiltA;

    wxStaticText* m_medianTiltB;

    wxStaticText* m_minorSpread;

    wxStaticText* m_majorSpread;

    wxStaticText* m_majorAxis;
};