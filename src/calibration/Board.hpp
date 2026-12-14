#pragma once
#include <cv/CvImage.hpp>
#include <cv/CvContour.hpp>
#include "BoardPattern.hpp"
#include "detector/PatternParameters.hpp"
#include "Pose.hpp"


/**
 * @brief Represents the result of a calibration board detection process.
 *
 * This class stores the geometric and topological information of a detected board,
 * including its 3D pose relative to the camera. It uses a state-based design
 * where the object can represent a successful detection, a partial detection,
 * or a total failure via ErrorCode.
 */
class Board
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /**
     * @brief Result status of the board detection algorithm.
     */
    enum class ErrorCode {
        NONE,               ///< Detection and pose estimation successful.
        NOT_DETECTED,       ///< No board found in the image.
        POSE_NOT_SOLVED     ///< Board features found, but PnP solver failed.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Full constructor for a successfully detected and solved board. Sets ErrorCode to NONE.
     * @param image The source image.
     * @param patternType The type of board.
     * @param patternGeometry Geometry contraints of the board.
     * @param boardContour The boundary of the entire board.
     * @param marksContours Individual contours for each mark/corner.
     * @param imagePoints Detected 2D coordinates in pixels.
     * @param objectPoints Corresponding 3D coordinates in the board's local space.
     * @param pose The board pose.
     * @param axes2D Projected 2D points representing the XYZ coordinate axes.
     */
    Board(
        const CvImage& image,
		BoardPattern patternType,
        const std::shared_ptr<PatternParameters::Geometry>& patternGeometry,
        CvContour boardContour,
        std::vector<CvContour> marksContours,
        std::vector<cv::Point2f> imagePoints,
        std::vector<cv::Point3f> objectPoints,
        Pose pose,
        std::vector<cv::Point2f> axes2D
    );

    ~Board() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory for when no board features are not found.
     * @param image The source image.
     * @param patternType The type of board.
     * @param patternGeometry Geometry contraints of the board.
     * @return A Board object with ErrorCode::NOT_DETECTED.
     */
    static Board notDetected(
        const CvImage& image,
        BoardPattern patternType,
        const std::shared_ptr<PatternParameters::Geometry>& patternGeometry
    );

    /**
     * @brief Factory for when no board features are found, but pose estimation failed.
     * @param image The source image.
     * @param patternType The type of board.
     * @param patternGeometry Geometry contraints of the board.
     * @param boardContour The boundary of the entire board.
     * @param marksContours Individual contours for each mark/corner.
     * @param imagePoints Detected 2D coordinates in pixels.
     * @param objectPoints Corresponding 3D coordinates in the board's local space.
     * @return Board with ErrorCode::POSE_NOT_SOLVED.
     */
    static Board poseNotSolved(
        const CvImage& image,
        BoardPattern patternType,
        const std::shared_ptr<PatternParameters::Geometry>& patternGeometry,
        CvContour boardContour,
        std::vector<cv::Point2f> imagePoints,
        std::vector<cv::Point3f> objectPoints
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------
    
    /** @brief Gets the image object of the board. */
    const CvImage& image() const;

    /** @brief Gets board pattern type. */
    BoardPattern patternType() const;

    /** @brief Gets board geometry. */
    const std::shared_ptr<PatternParameters::Geometry>& patternGeometry() const;

    /** @brief Gets detected board contour. */
    const CvContour& boardContour() const;

    /** @brief Gets detected mrks contour. */
    const std::vector<CvContour>& marksContours() const;

    /** @brief Gets the 2D pixel coordinates of the detected features. */
    const std::vector<cv::Point2f>& imagePoints() const;

    /** @brief Gets the 3D world coordinates of the board features. */
    const std::vector<cv::Point3f>& objectPoints() const;

    /** @brief Gets the calculated 3D pose (Extrinsics). */
    const Pose& pose() const;

    /** @brief Gets the projected 2D image points of the board's coordinate axes. */
    const std::vector<cv::Point2f>& axes() const;

    /** @brief Returns the error status of the board detection. */
    ErrorCode errorCode() const;

    /** @brief Helper to check if the board was detected. */
    bool isDetected() const;

    /** @brief Helper to check if the board pose was solved. */
    bool hasPose() const;

private:
	// Private default constructor to enforce use of parameterized constructors and factories.
    Board() = default;

private:
    CvImage image_;

	BoardPattern patternType_;

    std::shared_ptr<PatternParameters::Geometry> patternGeometry_;

    CvContour boardContour_;

    std::vector<CvContour> marksContours_;

    std::vector<cv::Point2f> imagePoints_;      // 2D observed points

    std::vector<cv::Point3f> objectPoints_;     // 3D world points

	Pose pose_;                                 // Rotation and translation vectors

    std::vector<cv::Point2f> axes2D_;

    ErrorCode errorCode_;
};
