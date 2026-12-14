#pragma once


/**
 * @brief High-level configuration parameters for multi-camera calibration.
 *
 * This class encapsulates much lower-level flags in a user-friendly
 * interface.
 */
class MultiCameraCalibrationParameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    /** @brief Default values for multi-camera calibration parameters. */
    struct Defaults {
        static constexpr int referenceCamera{ 0 };
        static constexpr int minCornersForPnP{ 4 };
        static constexpr int minSharedFramesForEdge{ 3 };
        static constexpr double maxPnPReprojError{ 2.0 };
        static constexpr double huberLossDelta{ 1.0 };
        static constexpr bool useRansacPnP{ true };
        static constexpr int maxSolverIterations{ 200 };
        static constexpr bool solverVerbose{ false };
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /** @brief Default constructor. Initializes all parameters to Defaults. */
    MultiCameraCalibrationParameters() = default;

    ~MultiCameraCalibrationParameters() = default;


public:
    // ID of the camera used as the reference coordinate frame.
    int referenceCamera{ Defaults::referenceCamera };

    // Minimum number of detected board corners required for PnP estimation.
    int minCornersForPnP{ Defaults::minCornersForPnP };

    // Minimum number of shared board observations required to connect cameras.
    int minSharedFramesForEdge{ Defaults::minSharedFramesForEdge };

    // Maximum allowed reprojection error in pixels for PnP poses.
    double maxPnPReprojError{ Defaults::maxPnPReprojError };

    // Scaling threshold (delta) for Huber robust loss in optimization.
    double huberLossDelta{ Defaults::huberLossDelta };

    // Enables RANSAC during PnP pose estimation when true.
    bool useRansacPnP{ Defaults::useRansacPnP };

    // Maximum number of iterations allowed for the nonlinear solver.
    int maxSolverIterations{ Defaults::maxSolverIterations };

    // Enables verbose solver logging output when true.
    bool solverVerbose{ Defaults::solverVerbose };
};