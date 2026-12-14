#pragma once
#include <opencv2/calib3d.hpp>


/**
 * @brief Represents a rotation matrix and translation vector in 3D space, with
 * some helpers.
 */
class Pose
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    Pose(
        cv::Matx33d R = cv::Matx33d::eye(),
        cv::Vec3d t = cv::Vec3d(0, 0, 0)
    );

    ~Pose();


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /** @brief Returns an identity pose with no rotation and zero translation. */
    static Pose identity();

    /**
     * @brief Constructs a pose from a 6-element array [angle-axis(3), t(3)].
     * @param p Pointer to at least six doubles representing angle-axis and translation.
     * @return Reconstructed Pose instance.
     */
    static Pose fromParams(const double* p);


    //-----------------------------------------------------------------------------
    // Logical operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Composes two poses where (*this * other) applies other first, then *this.
     * @param other Pose applied first to an input point.
     * @return Combined Pose transformation.
     */
    Pose operator*(const Pose& other) const;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Serializes the pose into a 6-element array [angle-axis(3), t(3)].
     * @return Array of six doubles suitable for parameter blocks such as Ceres.
     */
    std::array<double, 6> toParams() const;

    /**
     * @brief Converts the rotation matrix to a Rodrigues rotation vector.
     * @return Angle-axis rotation vector corresponding to R.
     */
    cv::Vec3d rvec() const;

    /**
     * @brief Transforms a 3D point by applying p_out = R * p_in + t.
     * @param p Input 3D point.
     * @return Transformed 3D point.
     */
    cv::Point3d apply(const cv::Point3d& p) const;

    /**
     * @brief Computes the inverse rigid transformation.
     * @return Inverse pose such that pose.inverse() * pose is identity.
     */
    Pose inverse() const;

public:
    // 3x3 rotation matrix, initialized to identity.
    cv::Matx33d R;

    // 3D translation vector, initialized to zero.
    cv::Vec3d t;
};