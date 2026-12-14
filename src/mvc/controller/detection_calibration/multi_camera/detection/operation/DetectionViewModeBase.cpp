#include "DetectionViewModeBase.hpp"
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>


DetectionViewModeBase::DetectionViewModeBase(
    Context ctx,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger),
    context(std::move(ctx))
{
    if (!context.view)
        throw std::invalid_argument("view is nullptr");

    if (!context.model)
        throw std::invalid_argument("model is nullptr");

    pluginRenderer_ = std::make_unique<PluginRenderer>(context.view->GetCamerasPanel());
}

/////////////////////////////////////////////////////

BoardRenderer::DrawOptions DetectionViewModeBase::GetBoardDrawOptions(CamerasPanel* camerasPanel)
{
    BoardRenderer::DrawOptions drawOptions;
    drawOptions.drawBoard = camerasPanel->IsDrawBoardEnabled();
    drawOptions.drawMarks = camerasPanel->IsDrawMarksEnabled();
    drawOptions.drawWCS = camerasPanel->IsDrawWCSEnabled();

    return drawOptions;
}

void DetectionViewModeBase::ClearAllCameraDisplays(CamerasPanel* camerasPanel)
{
    const std::vector<wxString> camerasIds = camerasPanel->GetCameras();

    for (const auto& id : camerasIds) camerasPanel->GetImageDisplay(id)->ClearDisplay();
}

void DetectionViewModeBase::UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults)
{
    for (const auto& r : pluginResults)
    {
        context.view->GetEvaluationPanel()->UpdatePluginResult(r);
    }
}

void DetectionViewModeBase::ClearAllDisplay()
{
    ClearAllCameraDisplays(context.view->GetCamerasPanel());
}

BoardRenderer::DrawOptions DetectionViewModeBase::getDrawOptions() const
{
    return GetBoardDrawOptions(context.view->GetCamerasPanel());
}

/////////////////////////////////////////////////////

void DetectionViewModeBase::shutdownImpl()
{
}
