#include "ConnectivityCheckPanel.hpp"
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/tooltip.h>
#include <wx/settings.h>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <algorithm>
#include <cmath>


constexpr double kNodeR = 36.0;
constexpr double kLayoutPad = 30.0;
constexpr double kHitDistance = 6.0;
constexpr double kEdgeWidth = 8.0;

const wxColour kPalette[] = {
    {70, 130, 220}, {160, 100, 200}, {60, 170, 160}, {220, 130, 70}, {130, 130, 130}
};
const wxColour kNeutralNode(130, 130, 130);   // used when no debug data is available


///////////////////////////////////////////////

ConnectivityCheckPanel::ConnectivityCheckPanel(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : RenderingPanel(parent, winid, pos, size, style, name)
{
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    Bind(wxEVT_PAINT, &ConnectivityCheckPanel::OnPaint, this);
    Bind(wxEVT_MOTION, &ConnectivityCheckPanel::OnMotion, this);
    Bind(wxEVT_SIZE, &ConnectivityCheckPanel::OnSize, this);
    Bind(wxEVT_LEAVE_WINDOW, &ConnectivityCheckPanel::OnLeave, this);
}

///////////////////////////////////////////////

void ConnectivityCheckPanel::SetRig(Rig rig)
{
    m_rig = std::make_unique<Rig>(std::move(rig));
    m_debug.reset();
    m_hoveredEdge = nullptr;

    RebuildLayout();
    RebuildComponents();
    Render();
}

void ConnectivityCheckPanel::SetDebug(std::shared_ptr<ConnectivityCheckDebug> debug)
{
    m_debug = std::move(debug);
    m_hoveredEdge = nullptr;
    UnsetToolTip();

    RebuildComponents();
    Render();
}

void ConnectivityCheckPanel::SetData(
    Rig rig,
    std::shared_ptr<ConnectivityCheckDebug> debug)
{
    m_rig = std::make_unique<Rig>(std::move(rig));
    m_debug = std::move(debug);
    m_hoveredEdge = nullptr;
    UnsetToolTip();

    RebuildLayout();
    RebuildComponents();
    Render();
}

void ConnectivityCheckPanel::ClearData()
{
    // Keep the rig: the skeleton must remain visible
    m_debug.reset();
    m_hoveredEdge = nullptr;
    UnsetToolTip();

    RebuildComponents();
    Render();
}

void ConnectivityCheckPanel::Render()
{
    Refresh();
}

///////////////////////////////////////////////

void ConnectivityCheckPanel::RebuildLayout()
{
    m_pos.clear();
    if (!m_rig) return;

    const wxSize sz = GetClientSize();

    std::vector<std::string> cams = m_rig->camerasIds();
    if (cams.empty())
        return;

    std::sort(cams.begin(), cams.end());

    const double cx = sz.x / 2.0;
    const double cy = sz.y / 2.0;
    const double R = std::max(10.0, std::min(sz.x, sz.y) / 2.0 - kNodeR - kLayoutPad);

    for (size_t i = 0; i < cams.size(); ++i)
    {
        const double a = 2.0 * M_PI * static_cast<double>(i) / cams.size() - M_PI / 2.0;
        m_pos[cams[i]] = { cx + R * std::cos(a), cy + R * std::sin(a) };
    }
}

void ConnectivityCheckPanel::RebuildComponents()
{
    m_component.clear();
    if (!m_debug)
        return;

    const auto& comps = m_debug->components();
    for (size_t i = 0; i < comps.size(); ++i)
    {
        for (const std::string& id : comps[i])
        {
            m_component[id] = i;
        }
    }
}

wxColour ConnectivityCheckPanel::EdgeColour(const ConnectivityCheckDebug::Edge& e)
{
    if (!e.active)          return wxColour(200, 60, 60);
    if (e.meetsCriteria)    return wxColour(60, 160, 80);

    return  wxColour(230, 150, 30);
}

void ConnectivityCheckPanel::DrawEdges(
    wxGraphicsContext& gc,
    const wxColour& text,
    const wxColour& bg)
{
    // Two passes: inactive first so active edges are drawn on top
    for (int pass = 0; pass < 2; ++pass)
    {
        const bool drawActive = (pass == 1);

        for (const auto& e : m_debug->edges())
        {
            if (e.active != drawActive) continue;

            const auto ia = m_pos.find(e.camA);
            const auto ib = m_pos.find(e.camB);
            if (ia == m_pos.end() || ib == m_pos.end()) continue;   // camera not in rig

            const wxPoint2DDouble& a = ia->second;
            const wxPoint2DDouble& b = ib->second;

            const bool bottleneck = e.camA == m_debug->bottleneckA() &&
                e.camB == m_debug->bottleneckB();
            if (bottleneck)
            {
                gc.SetPen(gc.CreatePen(
                    wxGraphicsPenInfo(wxColour(40, 120, 255, 90)).Width(kEdgeWidth)));
                gc.StrokeLine(a.m_x, a.m_y, b.m_x, b.m_y);
            }

            wxGraphicsPenInfo info(EdgeColour(e));
            info.Width(kEdgeWidth);
            if (!e.active) info.Style(wxPENSTYLE_SHORT_DASH);

            gc.SetPen(gc.CreatePen(info));
            gc.StrokeLine(a.m_x, a.m_y, b.m_x, b.m_y);

            DrawEdgeLabel(gc, e, a, b, bg);
        }
    }
}

void ConnectivityCheckPanel::DrawEdgeLabel(
    wxGraphicsContext& gc,
    const ConnectivityCheckDebug::Edge& e,
    const wxPoint2DDouble& a,
    const wxPoint2DDouble& b,
    const wxColour& bg)
{
    // Background keeps the label readable over crossings
    const wxString label = wxString::Format(
        "%zu%s",
        e.sharedFrameSets,
        e.isBridge ? " (bridge)" : "");

    double tw, th;
    gc.GetTextExtent(label, &tw, &th);

    const double mx = (a.m_x + b.m_x) / 2 - tw / 2;
    const double my = (a.m_y + b.m_y) / 2 - th / 2;

    gc.SetBrush(wxBrush(bg));
    gc.SetPen(*wxTRANSPARENT_PEN);

    gc.DrawRoundedRectangle(mx - 3, my - 1, tw + 6, th + 2, 3);
    gc.DrawText(label, mx, my);
}

void ConnectivityCheckPanel::DrawNodes(
    wxGraphicsContext& gc,
    const wxColour& text)
{
    for (const auto& [id, p] : m_pos)
    {
        wxColour fill = kNeutralNode;
        if (m_debug)
        {
            const auto it = m_component.find(id);
            if (it != m_component.end())
            {
                fill = kPalette[it->second % std::size(kPalette)];
            }
        }

        gc.SetBrush(wxBrush(fill));
        gc.SetPen(wxPen(text, 1));

        gc.DrawEllipse(p.m_x - kNodeR, p.m_y - kNodeR, 2 * kNodeR, 2 * kNodeR);

        const wxString label{ id };
        double tw, th;
        gc.GetTextExtent(label, &tw, &th);

        gc.SetFont(GetFont(), *wxWHITE);

        gc.DrawText(label, p.m_x - tw / 2, p.m_y - th / 2);
    }

    gc.SetFont(GetFont(), text);   // restore once, after the loop
}

const ConnectivityCheckDebug::Edge* ConnectivityCheckPanel::HitTestEdge(const wxPoint2DDouble& p) const
{
    if (!m_debug) return nullptr;

    for (const auto& e : m_debug->edges())
    {
        const auto ia = m_pos.find(e.camA);
        const auto ib = m_pos.find(e.camB);
        if (ia == m_pos.end() || ib == m_pos.end()) continue;

        const wxPoint2DDouble& a = ia->second;
        const wxPoint2DDouble& b = ib->second;

        const double abx = b.m_x - a.m_x;
        const double aby = b.m_y - a.m_y;
        const double len2 = abx * abx + aby * aby;

        double t = 0.0;
        if (len2 > 0.0)
        {
            t = std::clamp(((p.m_x - a.m_x) * abx + (p.m_y - a.m_y) * aby) / len2, 0.0, 1.0);
        }

        const wxPoint2DDouble q(a.m_x + t * abx, a.m_y + t * aby);
        if (p.GetDistance(q) < kHitDistance)
            return &e;
    }
    return nullptr;
}

void ConnectivityCheckPanel::OnPaint(wxPaintEvent&)
{
    wxAutoBufferedPaintDC dc(this);
    dc.SetBackground(wxBrush(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW)));
    dc.Clear();

    if (!m_rig || m_pos.empty()) return;

    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc) return;

    const wxColour text = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
    const wxColour bg = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
    gc->SetFont(GetFont(), text);

    if (m_debug)
        DrawEdges(*gc, text, bg);   // only available with debug data

    DrawNodes(*gc, text);           // always drawn
}

void ConnectivityCheckPanel::OnMotion(wxMouseEvent& event)
{
    const auto* hit = HitTestEdge(wxPoint2DDouble(event.GetX(), event.GetY()));

    // Only touch the tooltip when the hovered edge changes (avoids flicker)
    if (hit == m_hoveredEdge)
        return;

    m_hoveredEdge = hit;

    if (!hit)
    {
        UnsetToolTip();
        return;
    }

    SetToolTip(wxString::Format(
        "%s - %s\n%zu shared frame-sets\n%s%s",
        hit->camA, hit->camB, hit->sharedFrameSets,
        hit->active ? "Link active" : "Link too weak",
        hit->isBridge ? "\nOnly path between two groups" : ""
    ));
}

void ConnectivityCheckPanel::OnSize(wxSizeEvent& e)
{
    RebuildLayout();
    Refresh();

    e.Skip();
}

void ConnectivityCheckPanel::OnLeave(wxMouseEvent& event)
{
    m_hoveredEdge = nullptr;
    UnsetToolTip();
    event.Skip();
}