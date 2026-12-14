#pragma once
#include <calibration/calibrator/CalibratedCamera.hpp>
#include "calibrated_rig/EvaluatedCalibratedRig.hpp"
#include "EvaluatedCalibratedFrameSetEntry.hpp"


/**
 * @brief 
 * 
 */
class MultiCameraCalibrationResult
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a complete MultiCameraCalibrationResult.
     *
     * @param cameraId Id of the calibrated camera.
     * @param cameraMatrixRes Optimized intrinsic parameters.
     * @param distortionModelRes Optimized distortion coefficients.
     * @param evalCalibBoards Evaluation data for each individual board used in calibration.
     * @param evalCamModel Overall geometric evaluation of the final camera model.
     */
    MultiCameraCalibrationResult(
        EvaluatedCalibratedRig evaluatedRig,
        std::vector<EvaluatedCalibratedFrameSetEntry> evaluatedSets,
        std::unordered_map<std::string, CalibratedCamera> usedCameras,
        std::unordered_map<CameraId, std::string> cameraIdTranslator
    );

    ~MultiCameraCalibrationResult() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
     
    /** @brief  */
    const EvaluatedCalibratedRig& rig() const;

    /** @brief  */
    const std::vector<EvaluatedCalibratedFrameSetEntry>& evaluatedSets() const;

    /** @brief  */
    std::vector<std::string> camerasIds() const;

    /** @brief  */
    const std::unordered_map<std::string, CalibratedCamera>& usedCameras() const;
     
    /** @brief  */
    const std::unordered_map<CameraId, std::string>& cameraIdToString() const;
     
    /** @brief  */
    const std::unordered_map<std::string, CameraId>& stringToCameraId() const;
     
private:
    //
    EvaluatedCalibratedRig evaluatedRig_;

    //
    std::vector<EvaluatedCalibratedFrameSetEntry> evaluatedSets_;

    //
    std::unordered_map<std::string, CalibratedCamera> usedCameras_;

    //
    std::unordered_map<CameraId, std::string> cameraIdToString_;

    //
    std::unordered_map<std::string, CameraId> stringToCameraId_;
};