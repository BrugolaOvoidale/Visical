#pragma once
#include <memory>
#include <opencv2/core/mat.hpp>
#include "../Board.hpp"


/**
 * @brief Represents a physical board that has been localized in 3D space and
 * then calibrated.
 * 
 * This class stores the results of a camera-to-target calibration, including
 * the calibrated rotation and translation vectors and the associated
 * projection error metrics.
 */
class CalibratedBoard
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a calibrated board with specific pose and error data.
     * @param board A shared pointer of the detected board.
     * @param pose The calibrated board pose.
     * @param RMSerror Root Mean Square error of the projection in pixels.
     * @param maxError Maximum observed projection error in pixels.
     * @throws std::invalid_argument if board is not detected.
     */
    CalibratedBoard(
        const Board& board,
        Pose pose,
        double RMSerror,
        double maxError
    );

    ~CalibratedBoard() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
    
    /** @brief Returns the underlying detected board. */
    const Board& board() const;

    /** @brief Returns the Root Mean Square (RMS) reprojection error. */
    double RMSerror() const;

    /** @brief Returns the maximum reprojection error found across all points. */
    double maxError() const;

    /** @brief Returns the calibrated pose. */
    const Pose& pose() const;

private:
    // The physical board geometry.
    Board board_;

    // Pose object.
    Pose pose_;

    // Average reprojection accuracy.
    double RMSerror_;

    // Worst-case reprojection accuracy.
    double maxError_;
};
