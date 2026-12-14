#include "PluginRenderer.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/ContrastCheck/ContrastCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/FocusCheck/FocusCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/IlluminationCheck/IlluminationCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/OverexposureCheck/OverexposureCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/BoardsFOVCoverageCheck/BoardsFOVCoverageCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/TiltCheck/TiltCheck.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/plugins/CameraFOVCoverageCheck/CameraFOVCoverageCheck.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/plugins/CameraTiltCheck/CameraTiltCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set/plugins/CoVisibilityCheck/CoVisibilityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/ConnectivityCheck/ConnectivityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/PoseDiversityCheck/PoseDiversityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/RigFOVCoverageCheck/RigFOVCoverageCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationResult.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/calibrated_rig/plugins/CalibratedRigConnectivityCheck/CalibratedRigConnectivityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/calibrated_rig/plugins/CalibratedRigPoseDiversityCheck/CalibratedRigPoseDiversityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/calibrated_rig/plugins/CalibratedRigFOVCoverageCheck/CalibratedRigFOVCoverageCheck.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/ContrastCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/FocusCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/IlluminationCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/OverexposureCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/FOVCoverageCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/TiltCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/CoVisibilityCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/ConnectivityCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/PoseDiversityCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/RigFOVCoverageCheckPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>


static const std::vector<std::shared_ptr<PluginResult>> EMPTY_RESULTS;

/////////////////////////////////////////////////////

PluginRenderer::PluginRenderer(CamerasPanel* view)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	view_ = view;
}

PluginRenderer::~PluginRenderer() = default;

/////////////////////////////////////////////////////

bool PluginRenderer::render(
	const std::string& pluginId,
	const std::shared_ptr<EvaluatedBoard>& evaluatedBoard)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedBoard ? 
        evaluatedBoard->assessments() :
        EMPTY_RESULTS;

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == ContrastCheck::ID)
    {
        auto* panel = dynamic_cast<ContrastCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new ContrastCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        panel->SetData(
            evaluatedBoard ? evaluatedBoard->object() : nullptr,
            std::dynamic_pointer_cast<ContrastCheckDebug>(deb)
        );
    }
    else if (pluginId == FocusCheck::ID)
    {
        auto* panel = dynamic_cast<FocusCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new FocusCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        if (evaluatedBoard)
        {
            panel->SetData(
                evaluatedBoard ? evaluatedBoard->object() : nullptr,
                std::dynamic_pointer_cast<FocusCheckDebug>(deb)
            );
        }
    }
    else if (pluginId == IlluminationCheck::ID)
    {
        auto* panel = dynamic_cast<IlluminationCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new IlluminationCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        if (evaluatedBoard)
        {
            panel->SetData(
                evaluatedBoard ? evaluatedBoard->object() : nullptr,
                std::dynamic_pointer_cast<IlluminationCheckDebug>(deb)
            );
        }
    }
    else if (pluginId == OverexposureCheck::ID)
    {
        auto* panel = dynamic_cast<OverexposureCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new OverexposureCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        if (evaluatedBoard)
        {
            panel->SetData(
                evaluatedBoard ? evaluatedBoard->object() : nullptr,
                std::dynamic_pointer_cast<OverexposureCheckDebug>(deb)
            );
        }
    }
    else
    {
        return false;
    }

    return true;
}

bool PluginRenderer::render(
    const std::string& pluginId,
    const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedSequence ?
        evaluatedSequence->assessments() :
        EMPTY_RESULTS;

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == BoardsFOVCoverageCheck::ID)
    {
        auto* panel = dynamic_cast<FOVCoverageCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new FOVCoverageCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        std::unique_ptr<CvImage> fullImage{ nullptr };
        if (evaluatedSequence)
        {
            const std::vector<std::shared_ptr<Board>>& boards = evaluatedSequence->object();
            if (!boards.empty())
                fullImage = std::make_unique<CvImage>(boards.back()->image());
        }

        panel->SetData(
            std::move(fullImage),
            std::dynamic_pointer_cast<FOVCoverageCheckDebug>(deb)
        );
    }
    else if (pluginId == TiltCheck::ID)
    {
        auto* panel = dynamic_cast<TiltCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new TiltCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        panel->SetData(
            evaluatedSequence ? evaluatedSequence->object() : std::vector<std::shared_ptr<Board>>{},
            std::dynamic_pointer_cast<TiltCheckDebug>(deb)
        );
    }
    else
    {
        return false;
    }

    return true;
}

bool PluginRenderer::render(
    const std::string& pluginId,
    const EvaluatedCalibratedCamera& evaluatedCamera)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedCamera.assessments();

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == CameraFOVCoverageCheck::ID)
    {
        auto* panel = dynamic_cast<FOVCoverageCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new FOVCoverageCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        panel->SetData(
            std::make_unique<CvImage>(evaluatedCamera.object().calibratedBoards().back().board().image()),
            std::dynamic_pointer_cast<FOVCoverageCheckDebug>(deb)
        );
    }
    else if (pluginId == CameraTiltCheck::ID)
    {
        auto* panel = dynamic_cast<TiltCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new TiltCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        const std::vector<CalibratedBoard>& calibratedBoards = evaluatedCamera.object().calibratedBoards();
        std::vector<std::shared_ptr<Board>> boards;
        boards.reserve(calibratedBoards.size());

        for (const auto& cb : calibratedBoards) boards.push_back(std::make_shared<Board>(cb.board()));

        panel->SetData(
            boards,
            std::dynamic_pointer_cast<TiltCheckDebug>(deb)
        );
    }
    else
    {
        return false;
    }

    return true;
}

bool PluginRenderer::render(
    const std::string& pluginId,
    const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet,
    Rig rig)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedSet ?
        evaluatedSet->assessments() :
        EMPTY_RESULTS;

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == CoVisibilityCheck::ID)
    {
        auto* panel = dynamic_cast<CoVisibilityCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new CoVisibilityCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        std::unordered_map<std::string, std::shared_ptr<Board>> frameSet;

        if (evaluatedSet)
        {
            const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detResMap =
                evaluatedSet->object()->frameSet();

            frameSet.reserve(detResMap.size());

            for (const auto& [camId, d] : detResMap) frameSet.emplace(camId, d->evaluatedBoard()->object());
        }

        panel->SetData(
            std::move(frameSet),
            std::move(rig),
            std::dynamic_pointer_cast<CoVisibilityCheckDebug>(deb)
        );
    }
    else
    {
        return false;
    }

    return true;
}

bool PluginRenderer::render(
    const std::string& pluginId,
    const std::shared_ptr<EvaluatedFrameSetSequence>& evaluatedSetSequence,
    Rig rig)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedSetSequence ?
        evaluatedSetSequence->assessments() :
        EMPTY_RESULTS;

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == ConnectivityCheck::ID)
    {
        auto* panel = dynamic_cast<ConnectivityCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new ConnectivityCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        panel->SetData(
            std::move(rig),
            std::dynamic_pointer_cast<ConnectivityCheckDebug>(deb)
        );
    }
    else if (pluginId == PoseDiversityCheck::ID)
    {
        auto* panel = dynamic_cast<PoseDiversityCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new PoseDiversityCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }
        
        panel->SetData(
            std::dynamic_pointer_cast<PoseDiversityCheckDebug>(deb)
        );
    }
    else if (pluginId == RigFOVCoverageCheck::ID)
    {
        auto* panel = dynamic_cast<RigFOVCoverageCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new RigFOVCoverageCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        std::unordered_map<std::string, CvImage> frameSet;

        if (evaluatedSetSequence)
        {
            const std::vector<std::shared_ptr<DetectionFrameSetResult>>& detVec = evaluatedSetSequence->object();

            if (!detVec.empty())
            {
                const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detResMap = detVec.back()->frameSet();

                frameSet.reserve(detResMap.size());

                for (const auto& [camId, d] : detResMap) frameSet.emplace(camId, d->evaluatedBoard()->object()->image());
            }
        }

        panel->SetData(
            std::move(frameSet),
            std::dynamic_pointer_cast<RigFOVCoverageCheckDebug>(deb)
        );
    }
    else
    {
        return false;
    }

    return true;
}

bool PluginRenderer::render(
    const std::string& pluginId,
    const MultiCameraCalibrationResult& calibrationResult,
    Rig rig)
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = calibrationResult.rig().assessments();

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [&pluginId](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == pluginId; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    if (pluginId == CalibratedRigConnectivityCheck::ID)
    {
        auto* panel = dynamic_cast<ConnectivityCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new ConnectivityCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        panel->SetData(
            std::move(rig),
            std::dynamic_pointer_cast<ConnectivityCheckDebug>(deb)
        );
    }
    else if (pluginId == CalibratedRigPoseDiversityCheck::ID)
    {
        auto* panel = dynamic_cast<PoseDiversityCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new PoseDiversityCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }
        
        panel->SetData(
            std::dynamic_pointer_cast<PoseDiversityCheckDebug>(deb)
        );
    }
    else if (pluginId == CalibratedRigFOVCoverageCheck::ID)
    {
        auto* panel = dynamic_cast<RigFOVCoverageCheckPanel*>(view_->GetAuxiliaryPanel());

        if (!panel)
        {
            panel = new RigFOVCoverageCheckPanel(view_);

            view_->SetAuxiliaryPanel(panel);
        }

        std::unordered_map<std::string, CvImage> frameSet;

        const std::vector<EvaluatedCalibratedFrameSetEntry>& evaluatedSets = calibrationResult.evaluatedSets();

        if (!evaluatedSets.empty())
        {
            const std::unordered_map<CameraId, Board>& boardsMap = evaluatedSets.back().frameSet().object().frameSet();

            frameSet.reserve(boardsMap.size());

            for (const auto& [camId, b] : boardsMap) frameSet.emplace(calibrationResult.cameraIdToString().at(camId), b.image());
        }

        panel->SetData(
            std::move(frameSet),
            std::dynamic_pointer_cast<RigFOVCoverageCheckDebug>(deb)
        );
    }
    else
    {
        return false;
    }

    return true;
}
