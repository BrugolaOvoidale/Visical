#pragma once
#include <ceres/ceres.h>
#include <ceres/rotation.h>
#include <opencv2/core/types.hpp>
#include "../DistortionModel.hpp"


/**
 * @brief Ceres cost functor reprojecting a 3D board point into pixel space.
 *
 * Transforms a fixed 3D board point through a movable board pose (board to
 * world) and a movable camera extrinsic pose (world to camera), then projects
 * into pixel coordinates using fixed intrinsics and a distortion model.
 * Both pose parameter blocks use [angle-axis(3), t(3)].
 */
class ReprojectionCost
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a reprojection cost functor for a single observation.
     * @param boardPoint 3D point coordinate in the board frame.
     * @param observedPixel Observed 2D pixel coordinate in the image.
     * @param cameraMatrix Fixed 3x3 camera intrinsic matrix.
     * @param distortionModel Lens distortion model applied to normalized points.
     */
    ReprojectionCost(
        const cv::Point3d& boardPoint,
        const cv::Point2d& observedPixel,
        const cv::Matx33d& cameraMatrix,
        const DistortionModel& distortionModel
    );

    ~ReprojectionCost() = default;


    //-----------------------------------------------------------------------------
    // Operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Evaluates the 2D pixel reprojection residual for Ceres.
     * @param camExtrinsic Camera extrinsic parameters [angle-axis(3), t(3)] (world to camera).
     * @param boardPose Board pose parameters [angle-axis(3), t(3)] (board to world).
     * @param residuals Output array of 2 reprojection error values (u and v).
     * @return True if evaluation succeeded.
     */
    template <typename T>
    bool operator()(
        const T* const camExtrinsic,
        const T* const boardPose,
        T* residuals
        ) const;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Creates a Ceres auto-differentiated cost function for this functor.
     * @param boardPoint 3D point coordinate in the board frame.
     * @param observedPixel Observed 2D pixel coordinate in the image.
     * @param cameraMatrix Fixed 3x3 camera intrinsic matrix.
     * @param distortionModel Lens distortion model applied to normalized points.
     * @return Newly allocated Ceres CostFunction instance.
     */
    static ceres::CostFunction* Create(
        const cv::Point3d& boardPoint,
        const cv::Point2d& observedPixel,
        const cv::Matx33d& cameraMatrix,
        const DistortionModel& distortionModel
    );

private:
    // 3D point in board coordinates.
    cv::Point3d boardPt_;

    // Observed 2D pixel coordinate.
    cv::Point2d obs_;

    // Fixed 3x3 camera intrinsic matrix.
    cv::Matx33d cameraMatrix_;

    // Lens distortion model.
    DistortionModel distortionModel_;
};

#include "ReprojectionCost.inl"