#pragma once
#include <wx/glcanvas.h>
#include <wx/event.h>


/**
 * @brief wxWidgets OpenGL canvas for rendering interactive 3D scenes.
 *
 * Manages an OpenGL context, orbit/pan/zoom camera controls, optional
 * reference grid and world axes, and rendering of 3D point and line sets.
 */
class OpenGLCanvas : public wxGLCanvas
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /** @brief 3D Cartesian coordinate in world space. */
    struct Point3D
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    /** @brief Normalized RGB color value. */
    struct Color3
    {
        float r = 1.0f;
        float g = 1.0f;
        float b = 1.0f;
    };

    // A set of independent 3D points sharing a color and point size.
    struct PointSet3D
    {
        // 3D point coordinates in the set.
        std::vector<Point3D> points;

        // Color applied to all points in the set.
        Color3 color{ 1.0f, 0.85f, 0.2f };

        // Point size in pixels.
        float pointSize = 6.0f;
    };

    // A set of independent line segments sharing a color and line width.
    // Each entry is one segment (start, end), not a connected polyline,
    // so callers don't need to worry about accidental shared vertices.
    struct LineSet3D
    {
        // List of independent (start, end) line segments.
        std::vector<std::pair<Point3D, Point3D>> segments;

        // Color applied to all segments in the set.
        Color3 color{ 0.3f, 0.8f, 1.0f };

        // Line width in pixels.
        float lineWidth = 1.0f;
    };

    // A full scene is just a bag of primitive sets. Order doesn't matter for
    // correctness (there's no blending/transparency here), only for readability
    // when building it.
    struct Scene3D
    {
        // Collection of 3D point sets to render.
        std::vector<PointSet3D> pointSets;

        // Collection of 3D line segment sets to render.
        std::vector<LineSet3D> lineSets;

        /** @brief Removes all point sets and line sets from the scene. */
        void Clear()
        {
            pointSets.clear();
            lineSets.clear();
        }
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs an OpenGL canvas window.
     * @param parent Parent wxWindow.
     * @param dispAttrs Requested OpenGL display attributes.
     * @param id Window identifier.
     * @param pos Initial window position.
     * @param size Initial window size.
     * @param style Window style flags.
     * @param name Window name.
     * @param palette Color palette used for indexed display modes.
     */
    explicit OpenGLCanvas(
        wxWindow* parent,
        const wxGLAttributes& dispAttrs = DefaultCanvasAttrs(),
        wxWindowID id = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxFULL_REPAINT_ON_RESIZE,
        const wxString& name = wxGLCanvasName,
        const wxPalette& palette = wxNullPalette
    );

    ~OpenGLCanvas() override;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Returns the default OpenGL display attributes for the canvas.
     * @return Default wxGLAttributes configuration.
     */
    static wxGLAttributes DefaultCanvasAttrs();


    /**
     * Replaces the current scene and repaints. Cheap enough to call
     * every time new detection results arrive; for very large/frequent
     * updates consider debouncing on the caller's sid.
     */
    void SetScene(Scene3D scene);

    /** @brief Clears the current scene and triggers a repaint. */
    void ClearScene();

    /** @brief Toggles visibility of the reference grid and repaints. */
    void ShowGrid(bool show) { m_showGrid = show; Refresh(false); }

    /** @brief Toggles visibility of the world coordinate axes and repaints. */
    void ShowWorldAxes(bool show) { m_showWorldAxes = show; Refresh(false); }

    /** @brief Camera control. */
    void ResetView();

    /** @brief Sets the clear/background color and repaints. */
    void SetBackgroundColor(Color3 c) { m_bgColor = c; Refresh(false); }

private:
    // Ensures the OpenGL context exists and is current for this canvas.
    void EnsureContext();

    // Configures the OpenGL viewport and projection/view matrices.
    void SetupViewport();

    // Clears the buffer and draws the grid, axes, and scene.
    void Render();

    // Draws a reference grid on the ground plane.
    void DrawGrid(
        float size,
        int divisions
    ) const;

    // Draws X, Y, and Z world axes starting at the origin.
    void DrawWorldAxes(float length) const;

    // Draws all point sets and line sets in m_scene.
    void DrawScene() const;


    //-----------------------------------------------------------------------------
    // Events
    //-----------------------------------------------------------------------------

    void OnPaint(wxPaintEvent& event);

    void OnSize(wxSizeEvent& event);

    void OnMouseDown(wxMouseEvent& event);

    void OnMouseUp(wxMouseEvent& event);

    void OnMouseMove(wxMouseEvent& event);

    void OnMouseWheel(wxMouseEvent& event);

    void OnMouseCaptureLost(wxMouseCaptureLostEvent& event);

private:
    wxGLContext* m_context = nullptr;

    // Scene data to render. Owned by the canvas as a plain value; the
    // canvas doesn't know or care how it was produced.
    Scene3D m_scene;

    // Orbit camera state.
    float m_yaw = 35.0f;
    float m_pitch = 25.0f;
    float m_distance = 8.0f;
    float m_targetX = 0.0f, m_targetY = 0.0f, m_targetZ = 0.0f;

    // Mouse drag tracking.
    bool m_dragging = false;
    bool m_panning = false;
    wxPoint m_lastMousePos;

    // Display options.
    bool m_showGrid = true;
    bool m_showWorldAxes = true;
    Color3 m_bgColor{ 0.12f, 0.12f, 0.14f };
};