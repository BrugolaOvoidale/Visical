#pragma once
#include <calibration/CameraIntrinsics.hpp>
#include "camera_model/EvaluatedCalibratedCamera.hpp"
#include "EvaluatedCalibratedBoardEntry.hpp"


/**
 * @brief Container for the output of a camera calibration process.
 *
 * This class stores the optimized camera intrinsic and distortion
 * coefficients parameters, and the evaluation metrics for both the
 * individual calibration boards and the global camera model.
 */
class CalibrationResult
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a complete CalibrationResult.
     *
     * @param cameraId Id of the calibrated camera.
     * @param evalCamModel Overall geometric evaluation of the final camera model.
     * @param evalCalibBoards Evaluation data for each individual board used in calibration.
     * @param usedCameraIntrinsics Camera instrinsics used in calibration.
     */
    CalibrationResult(
        std::string cameraId,
        EvaluatedCalibratedCamera evalCamModel,
        std::vector<EvaluatedCalibratedBoardEntry> evalCalibBoards,
        CameraIntrinsics usedCameraIntrinsics
    );

    ~CalibrationResult() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
     
    /** @brief Returns the Id of the calibrated camera. */
    const std::string& cameraId() const;
     
    /** @brief Returns the overall evaluation of the camera. */
    const EvaluatedCalibratedCamera& evaluatedCalibratedCamera() const;

    /** @brief Returns evaluation metrics for all calibration boards.  */
    const std::vector<EvaluatedCalibratedBoardEntry>& evaluatedBoards() const;

    /** @brief Returns the camera intrinsics used for calibration. */
    const CameraIntrinsics& usedCameraIntrinsics() const;

private:
    // Camera Id.
    std::string cameraId_;

    // Global model evaluation.
    EvaluatedCalibratedCamera evalCamModel_;

    // Per-board evaluation data.
    std::vector<EvaluatedCalibratedBoardEntry> evalCalibBoards_;

    // Camera intrinsics used for calibration.
    CameraIntrinsics usedCameraIntrinsics_;
};