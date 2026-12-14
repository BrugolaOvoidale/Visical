#pragma once
#include "CalibratedCamera.hpp"
#include "CalibrationParameters.hpp"
#include "../CameraIntrinsics.hpp"


// Forward declarations
class Board;


/**
 * @brief Orchestrates the camera calibration process using calibration boards.
 *
 * This class consumes calibration boards and computes the intrinsic
 * and extrinsic camera parameters. It acts as a wrapper around sophisticated
 * optimization routines, converting high-level 'CalibrationParameters' into
 * specific solver flags and constraints.
 * You must call 'setCalibrationParameters' and 'setCameraParameters'
 * before attempting to run 'calibrateCamera'.
 */
class Calibrator
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Construct the calibrator.
     * @param camIntrinsics Object containing the parameters of the camera.
     */
    Calibrator(CameraIntrinsics camIntrinsics);
    
    ~Calibrator() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    // Checks if the provided boards contain enough points for a valid solution.
    static void validateCalibrationInput(
        const CameraIntrinsics& camIntrinsics,
        const std::vector<Board>& boards
    );

    // Verifies that camera and calibration settings are logically consistent.
    static void validateParameters(
        const CameraIntrinsics& camIntrinsics,
        const CalibrationParameters& calibParams
    );

    /**
     * @brief Configures the camera intrinsic parameters.
     * @param camIntrinsics Object containing the parameters of the camera.
     */
    void setCameraIntrinsics(CameraIntrinsics camIntrinsics);

    /**
    * Set calibration parameters
    * @param calibParams CalibrationParameters
    */
    void setCalibrationParameters(CalibrationParameters calibParams);

    /**
    * Calibrate camera using previously detected boards
    * @param std::vector<Board> Input boards
    * @return CalibratedCamera object containing calibration results
    * @throws If malformed input or invalid parameters combinations or OpenCV throws
    */
    CalibratedCamera calibrate(const std::vector<Board>& boards);

private:
    // Camera parameters
    CameraIntrinsics camIntrinsics_;

    // Calibration parameters
    CalibrationParameters calibParams_;
};
