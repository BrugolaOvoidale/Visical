#pragma once
#include <memory>
#include <gui_elements/marked_notebook/MarkedNotebook.hpp>


// Forward declarations
class MultiCameraCalibrationSummaryPanel;


class MultiCameraCalibrationSummaryNotebook : public MarkedNotebook
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationSummaryNotebook(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~MultiCameraCalibrationSummaryNotebook() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief  */
    void SetCameras(const std::vector<wxString>& cameras);

    /** @brief  */
    MultiCameraCalibrationSummaryPanel* GetCameraPage(const wxString& cameraId);

    /** @brief  */
    std::vector<MultiCameraCalibrationSummaryPanel*> GetAllCameraPages();

private:
    void BuildUI();

private:
    std::unordered_map<wxString, MultiCameraCalibrationSummaryPanel*> m_pages;
};