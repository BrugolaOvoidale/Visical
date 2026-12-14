#pragma once
#include "RenderingPanel.hpp"
#include <cv/CvImage.hpp>


// Forward declarations
class CvImage;
class FOVCoverageCheckDebug;
class ImagePanel;


class FOVCoverageCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    FOVCoverageCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~FOVCoverageCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(
        std::unique_ptr<CvImage> fullImage,
        std::shared_ptr<FOVCoverageCheckDebug> debug
    );

    void SetFullImage(std::unique_ptr<CvImage> fullImage);

    void SetDebug(std::shared_ptr<FOVCoverageCheckDebug> debug);

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

private:
    std::unique_ptr<CvImage> m_fullImage;

    std::shared_ptr<FOVCoverageCheckDebug> m_debug;

    ImagePanel* m_imagePanel;
};