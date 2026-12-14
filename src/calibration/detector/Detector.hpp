#pragma once
#include <opencv2/core/mat.hpp>
#include <memory>
#include <cv/CvContour.hpp>
#include "PatternParameters.hpp"
#include "../CameraIntrinsics.hpp"


// Forward declarations
class ChessboardParameters;
class CircleboardParameters;
class ArucoParameters;
class CharucoParameters;
class AprilTagParameters;
class CvImage;
class Board;
class Pose;


/**
 * @brief High-level engine for detecting calibration patterns in images.
 * 
 * This class handles the detection of calibration boards.
 * It uses camera intrinsics to project between 2D image space and 3D world space,
 * ultimately producing a Board object containing the localized features.
 */
class Detector
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor.
     * @param camIntrinsics Object containing the parameters of the camera.
     * @param detParams Object containing the detection parameters.
     */
    Detector(
        CameraIntrinsics camIntrinsics,
        const PatternParameters& detParams
    );
    Detector(
        CameraIntrinsics camIntrinsics,
        PatternParameters&& detParams
    );

    ~Detector() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Calculates the safety margin around the board in world units (mm). 
     * @param patternParameters Object containing the pattern parameters.
     * @throws std::invalid_argument If board pattern is not supported.
     */
    static float computeBoardMargin(const PatternParameters::Geometry& patternParameters);

    /**
     * @brief Configures the camera intrinsic parameters.
     * @param camIntrinsics Object containing the parameters of the camera.
     */
    void setCameraIntrinsics(CameraIntrinsics camIntrinsics);

    /**
     * @brief Returns the camera intrinsics object.
     */
    const CameraIntrinsics& getCameraIntrinsics();

    /**
     * @brief Configures the detector for parameters
     */
    void setDetectionParameters(const PatternParameters& detParams);
    void setDetectionParameters(PatternParameters&& detParams);

    /**
     * @brief Processes an image to find and localize the calibration board.
     * @param image The input image.
     * @return A shared pointer of a Board object. Check Board::ErrorCode() to verify if detection status.
     * @throws If invalid parameters combinations or OpenCV throws
     */
    Board detect(const CvImage& image);

private:
    // Internal structure to hold raw detection results.
    struct FindBoardResult {
        // True if the pattern was successfully localized.
        bool found = false;

        // Detected 2D coordinates in image pixels.
		std::vector<cv::Point2f> corners;
    };

    // Internal structure to hold ArUco-based detection results.
    struct FindArucoResult : public FindBoardResult {
        std::vector<int> arucoIds;

        std::vector<std::vector<cv::Point2f>> markerCorners;

        std::vector<int> markerIds;
    };

    // Entirely separate pipeline from 'detect' for common boards.
    Board findCommonTypesBoard(const CvImage& iconicImage);

    // Entirely separate pipeline from 'detect' for ArUco-based boards.
    Board findArucoBasedBoard(const CvImage& iconicImage);

    // Low-level OpenCV chessboard detection wrapper.
    FindBoardResult findChessboard(const cv::Mat& input) const;

    // Low-level OpenCV circle grid detection wrapper.
    FindBoardResult findCircleboard(const cv::Mat& input) const;

    // Low-level OpenCV ArUco detection wrapper.
    FindArucoResult findArucoBoard(const cv::Mat& input) const;

    // Low-level OpenCV ChArUco detection wrapper.
    FindArucoResult findCharucoBoard(const cv::Mat& input) const;

    // Low-level OpenCV AprilTag detection wrapper.
    FindArucoResult findAprilTagBoard(const cv::Mat& input) const;

    // Builds one CvContour per detected ArUco marker, directly
    // from the already-detected 2D marker corners.
    std::vector<CvContour> generateQuadMarksContour(const std::vector<std::vector<cv::Point2f>>& markerCorners) const;

    // Generates 3D coordinates for chessboard corners
    std::vector<cv::Point3f> generateChessboardObjectPoints() const;

    // Generates 3D coordinates for circle centers
    std::vector<cv::Point3f> generateCirclesObjectPoints() const;

    // Creates a contour representing the outer boundary of the board.
    CvContour generateBoardContour(
        const std::vector<cv::Point2f>& imagePoints,
        const std::vector<cv::Point3f>& worldPoints
    ) const;

    // Generates individual contours for each square on a chessboard.
    std::vector<CvContour> generateChessboardMarksContour(const std::vector<cv::Point2f>& corners) const;

    // Generate individual mark contours from detected corners
    std::vector<CvContour> generateCirclesMarksContour(
        const std::vector<cv::Point2f>& centers,
        const std::vector<cv::Point3f>& objectPoints,
        const Pose& pose
    ) const;

    // Generate the X, Y, Z 2D axes from the board center
    std::vector<cv::Point2f> generateAxes2D(
        const std::vector<cv::Point3f>& objectPoints,
        const Pose& pose
    );

private:
    // Camera parameters
    CameraIntrinsics camIntrinsics_;

    // Polymorphic storage for pattern settings.
    std::shared_ptr<PatternParameters> detectionParams_;
};
