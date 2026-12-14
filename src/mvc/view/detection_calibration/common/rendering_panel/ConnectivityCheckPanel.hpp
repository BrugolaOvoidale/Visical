#pragma once
#include "RenderingPanel.hpp"
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/ConnectivityCheck/ConnectivityCheck.hpp>


// Forward declarations
class Rig;
class wxGraphicsContext;


class ConnectivityCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ConnectivityCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~ConnectivityCheckPanel() = default;
    

    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetRig(Rig rig);

    void SetDebug(std::shared_ptr<ConnectivityCheckDebug> debug);

    void SetData(
        Rig rig,
        std::shared_ptr<ConnectivityCheckDebug> debug
    );

    // Removes debug info only; the skeleton remains
    void ClearData() override;

    void Render() override;

private:
    void RebuildLayout();

    void RebuildComponents();

    void DrawEdges(
        wxGraphicsContext& gc,
        const wxColour& text,
        const wxColour& bg
    );

    void DrawEdgeLabel(
        wxGraphicsContext& gc,
        const ConnectivityCheckDebug::Edge& e,
        const wxPoint2DDouble& a,
        const wxPoint2DDouble& b,
        const wxColour& bg
    );

    void DrawNodes(
        wxGraphicsContext& gc,
        const wxColour& text
    );

    const ConnectivityCheckDebug::Edge* HitTestEdge(const wxPoint2DDouble& p) const;

    static wxColour EdgeColour(const ConnectivityCheckDebug::Edge& e);


    void OnPaint(wxPaintEvent&);

    // Tooltip on hover: distance from cursor to each edge segment
    void OnMotion(wxMouseEvent&);

    void OnSize(wxSizeEvent&);

    void OnLeave(wxMouseEvent&);

private:
    std::unique_ptr<Rig> m_rig;

    std::shared_ptr<ConnectivityCheckDebug> m_debug;

    std::unordered_map<std::string, wxPoint2DDouble> m_pos;

    std::unordered_map<std::string, int> m_component;

    const ConnectivityCheckDebug::Edge* m_hoveredEdge = nullptr;
};