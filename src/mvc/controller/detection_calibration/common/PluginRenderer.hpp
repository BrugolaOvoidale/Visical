#pragma once
#include <string>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/EvaluatedBoard.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/EvaluatedCalibratedCamera.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set/EvaluatedFrameSet.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/EvaluatedFrameSetSequence.hpp>


// Forward declarations
class CamerasPanel;
class MultiCameraCalibrationResult;


/**
 * @brief Renders plugin visualization data into the cameras panel view.
 */
class PluginRenderer
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    PluginRenderer(CamerasPanel* view);

    ~PluginRenderer();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedBoard The board data to analyze.
     */
    bool render(
        const std::string& pluginId,
        const std::shared_ptr<EvaluatedBoard>& evaluatedBoard
    );

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedSequence The board-sequence data to analyze.
     */
    bool render(
        const std::string& pluginId,
        const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence
    );

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedCamera The calibrated camera to analyze.

     */
    bool render(
        const std::string& pluginId,
        const EvaluatedCalibratedCamera& evaluatedCamera
    );

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedSet The frame-set data to analyze.
     * @param rig The data for each camera.
    */
    bool render(
        const std::string& pluginId,
        const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet,
        Rig rig
    );

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedSetSequence The frame-set-sequence data to analyze.
     * @param rig The data for each camera.
    */
    bool render(
        const std::string& pluginId,
        const std::shared_ptr<EvaluatedFrameSetSequence>& evaluatedSetSequence,
        Rig rig
    );

    /**
     * @brief Generates debug visualization data for a specific plugin.
     * @param pluginId The unique identifier of the plugin.
     * @param evaluatedSetSequence The calibrated rig data to analyze.
     * @param rig The data for each camera.
    */
    bool render(
        const std::string& pluginId,
        const MultiCameraCalibrationResult& calibrationResult,
        Rig rig
    );

private:
    //
    CamerasPanel* view_;
};