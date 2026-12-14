#pragma once
#include <gui_elements/selection_toolbar/SelectionToolbar.hpp>


class CalibrationDatasetActions : public SelectionToolbar
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    enum Action
    {
        INCLUDE_ALL = wxID_HIGHEST + 1,
        EXCLUDE_ALL,
        INCLUDE_PROBLEMATIC,
        EXCLUDE_PROBLEMATIC,
        INVERT
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationDatasetActions(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CalibrationDatasetActions() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    // total: all entries, problematic: entries flagged "has issues",
    // included: currently checked entries.
    void SetCounts(
        int total,
        int problematic,
        int included
    );

private:
    void OnButtonImpl() override;

private:
    int m_total{ 0 };

    int m_problematic{ 0 };

    int m_included{ 0 };
};