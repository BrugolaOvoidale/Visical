#pragma once
#include <memory>
#include <unordered_map>
#include <opencv2/core/mat.hpp>
#include "CameraId.hpp"
#include "../Board.hpp"


/**
 * @brief Represents a set of detected boards across cameras evaluated during
 * calibration.
 *
 * Stores the per-camera board detections, the calibration RMS reprojection
 * error, the board pose, and whether the frame set was dropped.
 */
class CalibratedFrameSet
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a calibrated frame-set with pose and error data.
     * @param frameSet Map of detected boards keyed by camera ID.
     * @param RMSerror Root Mean Square error of the projection in pixels.
     * @param pose Pose of the board.
     * @throws std::invalid_argument if frameSet is empty or invalid.
     */
    CalibratedFrameSet(
        std::unordered_map<CameraId, Board> frameSet,
        double RMSerror,
        Pose pose
    );

    ~CalibratedFrameSet() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Creates a frame-set marked as dropped during calibration.
     * @param frameSet Map of detected boards keyed by camera ID.
     * @return A CalibratedFrameSet flagged as dropped.
     */
    static CalibratedFrameSet dropped(std::unordered_map<CameraId, Board> frameSet);


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the map of boards keyed by camera ID. */
    const std::unordered_map<CameraId, Board>& frameSet() const;

    /** @brief Returns the Root Mean Square (RMS) reprojection error. */
    double RMSerror() const;

    /** @brief Returns true if the calibrator did not use this frame set. */
    bool isDropped() const;

    /** @brief Returns the board pose. */
    const Pose& pose() const;

private:
    // Default constructor for internal factory construction.
    CalibratedFrameSet() = default;

private:
    // Map of detected boards keyed by camera ID.
    std::unordered_map<CameraId, Board> frameSet_;

    // True if the calibrator dropped this frame set.
    bool dropped_;

    // Average reprojection error in pixels.
    double RMSerror_;

    // Board pose.
    Pose pose_;
};