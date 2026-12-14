#pragma once
#include "RenderingPanel.hpp"
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>


// Forward declarations
class Board;
class Rig;
class CoVisibilityCheckDebug;


class CoVisibilityCheckPanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CoVisibilityCheckPanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~CoVisibilityCheckPanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(
        std::unordered_map<std::string, std::shared_ptr<Board>> frameSet,
        Rig rig,
        std::shared_ptr<CoVisibilityCheckDebug> debug
    );

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    OpenGLCanvas::Scene3D BuildScene() const;

private:
    std::unordered_map<std::string, std::shared_ptr<Board>> m_frameSet;

    std::unique_ptr<Rig> m_rig;

    std::shared_ptr<CoVisibilityCheckDebug> m_debug;

    OpenGLCanvas* m_openglCanvas;
};