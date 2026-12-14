#pragma once
#include "RenderingPanel.hpp"
#include <optional>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationResult.hpp>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>


class RigScenePanel : public RenderingPanel
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RigScenePanel(
        wxWindow* parent,
        wxWindowID winid = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize,
        long style = wxTAB_TRAVERSAL | wxNO_BORDER,
        const wxString& name = wxASCII_STR(wxPanelNameStr)
    );

    ~RigScenePanel() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void SetData(MultiCameraCalibrationResult calibrationData);

    void ClearData() override;

    void Render() override;

private:
    void BuildUI();

    static OpenGLCanvas::Scene3D BuildScene(const MultiCameraCalibrationResult& calibrationData);

private:
    std::optional<MultiCameraCalibrationResult> m_calibrationData;

    OpenGLCanvas* m_openglCanvas;
};