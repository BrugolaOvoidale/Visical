#pragma once
#include "RenderingPanel.hpp"
#include <optional>


// Forward declarations
class Board;
class FocusCheckDebug;
class ImagePanel;
class PixelEvent;


class FocusCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    FocusCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~FocusCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(
        const std::shared_ptr<Board>& board,
        const std::shared_ptr<FocusCheckDebug>& debug
    );

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    std::optional<wxString> BuildPixelTooltip(const wxPoint& pixel);


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    // Show pixel tooltip in the image display
    void OnPixelTooltip(const PixelEvent& event);

private:
    std::shared_ptr<Board> m_board;

    std::shared_ptr<FocusCheckDebug> m_debug;

    ImagePanel* m_imagePanel;
};