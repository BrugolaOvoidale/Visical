#pragma once
#include "IDetectionViewMode.hpp"
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/controller/BaseController.hpp>
#include <mvc/controller/detection_calibration/common/PluginRenderer.hpp>
#include <mvc/controller/detection_calibration/multi_camera/detection/operation/MultiCameraDetectionOperationUtility.hpp>

// Forward declarations
class CamerasPanel;
class DetectionOperation;
class MultiCameraDetectionModel;
class MultiCameraDetectionViewState;


/**
 * @brief Common plumbing for the multi-camera detection.
 */
class DetectionViewModeBase : public BaseController, public IDetectionViewMode
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /**
     * @brief Things both modes need..
     */
    struct Context
    {
        DetectionOperation* view;
        std::shared_ptr<MultiCameraDetectionModel> model;
        std::shared_ptr<MultiCameraDetectionViewState> viewState;
        std::shared_ptr<MultiCameraDetectionOperationUtility> utility;
        SharedObject<Rig> rig;
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~DetectionViewModeBase() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Builds board rendering options from a cameras panel.
     * @param camerasPanel Source cameras panel.
     * @return Configured board draw options.
     */
    static BoardRenderer::DrawOptions GetBoardDrawOptions(CamerasPanel* camerasPanel);

    /**
     * @brief Clears displayed overlays across all cameras in the panel.
     * @param camerasPanel Target cameras panel.
     */
    static void ClearAllCameraDisplays(CamerasPanel* camerasPanel);

protected:
    explicit DetectionViewModeBase(
        Context ctx,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    void UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults);

    void ClearAllDisplay();

    BoardRenderer::DrawOptions getDrawOptions() const;

private:
    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

public:
    Context context;

    std::unique_ptr<PluginRenderer> pluginRenderer_;
};