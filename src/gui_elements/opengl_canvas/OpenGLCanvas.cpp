#include "OpenGLCanvas.hpp"
#include <wx/dcclient.h>
#include <GL/gl.h>
#include <cmath>
#include <algorithm>
#include <limits>


OpenGLCanvas::OpenGLCanvas(
    wxWindow* parent,
    const wxGLAttributes& dispAttrs,
    wxWindowID id,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name,
    const wxPalette& palette)
    : wxGLCanvas(parent, dispAttrs, id, pos, size, style, name, palette)
{
    wxGLContextAttrs ctxAttrs;
    ctxAttrs.PlatformDefaults()
        .CompatibilityProfile()
        .EndList();

    m_context = new wxGLContext(this, nullptr, &ctxAttrs);
    if (!m_context->IsOK())
    {
        wxLogError("Failed to create a compatible OpenGL context.");
    }
    else
    {
        Bind(wxEVT_PAINT, &OpenGLCanvas::OnPaint, this);
        Bind(wxEVT_SIZE, &OpenGLCanvas::OnSize, this);
        Bind(wxEVT_LEFT_DOWN, &OpenGLCanvas::OnMouseDown, this);
        Bind(wxEVT_LEFT_UP, &OpenGLCanvas::OnMouseUp, this);
        Bind(wxEVT_RIGHT_DOWN, &OpenGLCanvas::OnMouseDown, this);
        Bind(wxEVT_RIGHT_UP, &OpenGLCanvas::OnMouseUp, this);
        Bind(wxEVT_MOTION, &OpenGLCanvas::OnMouseMove, this);
        Bind(wxEVT_MOUSEWHEEL, &OpenGLCanvas::OnMouseWheel, this);
        Bind(wxEVT_MOUSE_CAPTURE_LOST, &OpenGLCanvas::OnMouseCaptureLost, this);
    }

    SetScene(OpenGLCanvas::Scene3D());
}

OpenGLCanvas::~OpenGLCanvas()
{
    delete m_context;
}

///////////////////////////

wxGLAttributes OpenGLCanvas::DefaultCanvasAttrs()
{
    wxGLAttributes attrs;
    attrs.PlatformDefaults()
        .RGBA()
        .DoubleBuffer()
        .Depth(24)
        .EndList();

    return attrs;
}

void OpenGLCanvas::SetScene(Scene3D scene)
{
    m_scene = std::move(scene);
    Refresh(false);
}

void OpenGLCanvas::ClearScene()
{
    m_scene.Clear();
    Refresh(false);
}

void OpenGLCanvas::ResetView()
{
    m_yaw = 35.0f;
    m_pitch = 25.0f;
    m_distance = 8.0f;
    m_targetX = m_targetY = m_targetZ = 0.0f;
    Refresh(false);
}

void OpenGLCanvas::EnsureContext()
{
    SetCurrent(*m_context);
}

void OpenGLCanvas::SetupViewport()
{
    const wxSize size = GetClientSize() * GetContentScaleFactor();
    glViewport(0, 0, size.x, size.y);

    const double aspect = size.y > 0 ? double(size.x) / double(size.y) : 1.0;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    const double fovY = 45.0;
    const double nearZ = 0.05;
    const double farZ = 500.0;
    const double top = nearZ * std::tan(fovY * M_PI / 360.0);
    const double right = top * aspect;
    glFrustum(-right, right, -top, top, nearZ, farZ);

    glMatrixMode(GL_MODELVIEW);
}

void OpenGLCanvas::Render()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(m_bgColor.r, m_bgColor.g, m_bgColor.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glTranslatef(0.0f, 0.0f, -m_distance);
    glRotatef(m_pitch, 1.0f, 0.0f, 0.0f);
    glRotatef(m_yaw, 0.0f, 1.0f, 0.0f);
    glTranslatef(-m_targetX, -m_targetY, -m_targetZ);

    if (m_showGrid)
        DrawGrid(6.0f, 12);
    if (m_showWorldAxes)
        DrawWorldAxes(1.0f);

    DrawScene();
}

void OpenGLCanvas::DrawGrid(
    float size,
    int divisions) const
{
    glColor3f(0.35f, 0.35f, 0.38f);
    glBegin(GL_LINES);
    const float step = (2.0f * size) / divisions;
    for (int i = 0; i <= divisions; ++i)
    {
        const float v = -size + i * step;
        glVertex3f(v, 0.0f, -size);
        glVertex3f(v, 0.0f, size);
        glVertex3f(-size, 0.0f, v);
        glVertex3f(size, 0.0f, v);
    }
    glEnd();
}

void OpenGLCanvas::DrawWorldAxes(float length) const
{
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glColor3f(1, 0, 0); glVertex3f(0, 0, 0); glVertex3f(length, 0, 0);
    glColor3f(0, 1, 0); glVertex3f(0, 0, 0); glVertex3f(0, length, 0);
    glColor3f(0, 0, 1); glVertex3f(0, 0, 0); glVertex3f(0, 0, length);
    glEnd();
    glLineWidth(1.0f);
}

void OpenGLCanvas::DrawScene() const
{
    for (const auto& ps : m_scene.pointSets)
    {
        glPointSize(ps.pointSize);
        glColor3f(ps.color.r, ps.color.g, ps.color.b);
        glBegin(GL_POINTS);
        for (const auto& p : ps.points)
            glVertex3f(p.x, p.y, p.z);
        glEnd();
    }
    glPointSize(1.0f);

    for (const auto& ls : m_scene.lineSets)
    {
        glLineWidth(ls.lineWidth);
        glColor3f(ls.color.r, ls.color.g, ls.color.b);
        glBegin(GL_LINES);
        for (const auto& seg : ls.segments)
        {
            glVertex3f(seg.first.x, seg.first.y, seg.first.z);
            glVertex3f(seg.second.x, seg.second.y, seg.second.z);
        }
        glEnd();
    }
    glLineWidth(1.0f);
}

///////////////////////////

void OpenGLCanvas::OnSize(wxSizeEvent& event)
{
    if (IsShownOnScreen())
    {
        EnsureContext();
        SetupViewport();
    }
    event.Skip();
}

void OpenGLCanvas::OnPaint(wxPaintEvent&)
{
    wxPaintDC dc(this); // required even though we don't draw with it
    EnsureContext();
    SetupViewport();
    Render();
    SwapBuffers();
}

// Mouse interaction: left-drag orbits, right-drag pans, wheel zooms

void OpenGLCanvas::OnMouseDown(wxMouseEvent& event)
{
    m_lastMousePos = event.GetPosition();
    if (event.LeftDown())  m_dragging = true;
    if (event.RightDown()) m_panning = true;
    if (!HasCapture())
        CaptureMouse();
}

void OpenGLCanvas::OnMouseUp(wxMouseEvent&)
{
    m_dragging = false;
    m_panning = false;
    if (HasCapture())
        ReleaseMouse();
}

void OpenGLCanvas::OnMouseCaptureLost(wxMouseCaptureLostEvent&)
{
    // E.g. another window/dialog stole capture mid-drag; just stop
    // dragging cleanly instead of leaving state inconsistent.
    m_dragging = false;
    m_panning = false;
}

void OpenGLCanvas::OnMouseMove(wxMouseEvent& event)
{
    if (!m_dragging && !m_panning)
        return;

    const wxPoint pos = event.GetPosition();
    const int dx = pos.x - m_lastMousePos.x;
    const int dy = pos.y - m_lastMousePos.y;
    m_lastMousePos = pos;

    if (m_dragging)
    {
        m_yaw += dx * 0.4f;
        m_pitch += dy * 0.4f;
        m_pitch = std::clamp(m_pitch, -89.0f, 89.0f);
    }
    else if (m_panning)
    {
        const float yaw = m_yaw * float(M_PI) / 180.0f;
        const float pitch = m_pitch * float(M_PI) / 180.0f;
        const float cy = std::cos(yaw), sy = std::sin(yaw);
        const float cp = std::cos(pitch), sp = std::sin(pitch);

        // Camera axes in world space (rows of Rx(pitch) * Ry(yaw))
        const float rx = cy, ry = 0.0f, rz = sy;
        const float ux = sp * sy, uy = cp, uz = -sp * cy;

        // World units per pixel at the target's depth
        const float h = float(std::max(1, GetClientSize().y));
        const float panSpeed = 2.0f * m_distance * std::tan(45.0f * float(M_PI) / 360.0f) / h;

        // Grab-the-scene feel: scene follows the cursor, so target moves opposite
        m_targetX += (-rx * dx + ux * dy) * panSpeed;
        m_targetY += (-ry * dx + uy * dy) * panSpeed;
        m_targetZ += (-rz * dx + uz * dy) * panSpeed;
    }

    Refresh(false);
}

void OpenGLCanvas::OnMouseWheel(wxMouseEvent& event)
{
    const float delta = event.GetWheelRotation() / float(event.GetWheelDelta());
    m_distance *= std::pow(0.9f, delta);
    m_distance = std::clamp(m_distance, 0.1f, 100.0f);
    Refresh(false);
}