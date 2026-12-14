#include "Detector.hpp"
#include <opencv2/calib3d.hpp>
#include <opencv2/objdetect/charuco_detector.hpp>
#include <cv/CvImage.hpp>
#include "ChessboardParameters.hpp"
#include "CircleboardParameters.hpp"
#include "ArucoParameters.hpp"
#include "CharucoParameters.hpp"
#include "AprilTagParameters.hpp"
#include "../CameraIntrinsics.hpp"
#include "../Board.hpp"


Detector::Detector(
    CameraIntrinsics camIntrinsics,
    const PatternParameters& detParams)
	: camIntrinsics_(std::move(camIntrinsics))
{
    setDetectionParameters(detParams);
}

Detector::Detector(
    CameraIntrinsics camIntrinsics,
    PatternParameters&& detParams)
	: camIntrinsics_(std::move(camIntrinsics))
{
    setDetectionParameters(std::move(detParams));
}

//////////////////////////////////////////////////////

float Detector::computeBoardMargin(const PatternParameters::Geometry& patternParameters)
{
    if (const auto* chessGeometry = dynamic_cast<const ChessboardParameters::Geometry*>(&patternParameters))
    {
        return chessGeometry->squareSize * 1.5f;
    }
    else if (const auto* circleGeometry = dynamic_cast<const CircleboardParameters::Geometry*>(&patternParameters))
    {
        const float halfCenterDistance = circleGeometry->centerDistance * 0.5f;
        const float radius = circleGeometry->markDiameter * 0.5f;

        return halfCenterDistance + radius * 0.5f;
    }
    else if (const auto* arucoGeometry = dynamic_cast<const ArucoParameters::Geometry*>(&patternParameters))
    {
        return arucoGeometry->markerLength * /*1.5f*/0.15f;
    }
    else if (const auto* charucoGeometry = dynamic_cast<const CharucoParameters::Geometry*>(&patternParameters))
    {
        return charucoGeometry->charuco.getSquareLength() * 1.5f;
    }
    else if (const auto* aprilGeometry = dynamic_cast<const AprilTagParameters::Geometry*>(&patternParameters))
    {
        return aprilGeometry->aprilTag.getMarkerLength() * 1.5f;
    }

    throw std::invalid_argument("Unsupported pattern");
}

void Detector::setCameraIntrinsics(CameraIntrinsics camIntrinsics)
{
    camIntrinsics_ = std::move(camIntrinsics);
}

const CameraIntrinsics& Detector::getCameraIntrinsics()
{
    return camIntrinsics_;
}

void Detector::setDetectionParameters(const PatternParameters& detParams)
{
    switch (detParams.patternType())
    {
        case BoardPattern::CHESSBOARD:
            detectionParams_ = std::make_shared<ChessboardParameters>(static_cast<const ChessboardParameters&>(detParams));

            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            detectionParams_ = std::make_shared<CircleboardParameters>(static_cast<const CircleboardParameters&>(detParams));

            break;

        case BoardPattern::ARUCO:
            detectionParams_ = std::make_shared<ArucoParameters>(static_cast<const ArucoParameters&>(detParams));

            break;

        case BoardPattern::CHARUCO:
            detectionParams_ = std::make_shared<CharucoParameters>(static_cast<const CharucoParameters&>(detParams));

            break;

        case BoardPattern::APRIL_TAG:
            detectionParams_ = std::make_shared<AprilTagParameters>(static_cast<const AprilTagParameters&>(detParams));

            break;

        default:
            throw std::invalid_argument("Board pattern not supported");
    }
}

void Detector::setDetectionParameters(PatternParameters&& detParams)
{
    switch (detParams.patternType())
    {
        case BoardPattern::CHESSBOARD:
            detectionParams_ = std::make_shared<ChessboardParameters>(std::move(static_cast<ChessboardParameters&>(detParams)));

            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            detectionParams_ = std::make_shared<CircleboardParameters>(std::move(static_cast<CircleboardParameters&>(detParams)));

            break;

        case BoardPattern::ARUCO:
            detectionParams_ = std::make_shared<ArucoParameters>(std::move(static_cast<ArucoParameters&>(detParams)));

            break;

        case BoardPattern::CHARUCO:
            detectionParams_ = std::make_shared<CharucoParameters>(std::move(static_cast<CharucoParameters&>(detParams)));

            break;

        case BoardPattern::APRIL_TAG:
            detectionParams_ = std::make_shared<AprilTagParameters>(std::move(static_cast<AprilTagParameters&>(detParams)));

            break;

        default:
            throw std::invalid_argument("Board pattern not supported");
    }
}

Board Detector::detect(const CvImage& iconicImage)
{
    const BoardPattern patternType = detectionParams_->patternType();

    if (patternType == BoardPattern::CHESSBOARD || patternType == BoardPattern::SYMMETRIC_CIRCLES || patternType == BoardPattern::ASYMMETRIC_CIRCLES)
        return findCommonTypesBoard(iconicImage);

    if (patternType == BoardPattern::ARUCO || patternType == BoardPattern::CHARUCO || patternType == BoardPattern::APRIL_TAG)
        return findArucoBasedBoard(iconicImage);

    throw std::runtime_error("Board pattern not supported");
}

//////////////////////////////////////////////////////////////

Board Detector::findCommonTypesBoard(const CvImage& iconicImage)
{
    cv::Mat mat;

    if (iconicImage.channels() != 1)
        mat = iconicImage.toGray().mat();
    else
        mat = iconicImage.mat();

    const BoardPattern patternType = detectionParams_->patternType();
    std::shared_ptr<PatternParameters::Geometry> patternGeometry;
    Detector::FindBoardResult findResult;

    // Detect calibration pattern
    switch (patternType)
    {
        case BoardPattern::CHESSBOARD:
            findResult = findChessboard(mat);
            patternGeometry = std::make_shared<ChessboardParameters::Geometry>(
                std::static_pointer_cast<ChessboardParameters>(detectionParams_)->geometry
            );

            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            findResult = findCircleboard(mat);
            patternGeometry = std::make_shared<CircleboardParameters::Geometry>(
                std::static_pointer_cast<CircleboardParameters>(detectionParams_)->geometry
            );

            break;

        default:
            break;
    }

    if (!findResult.found)
    {
        return Board::notDetected(
                iconicImage,
                patternType,
                patternGeometry
            );
    }


    std::vector<cv::Point3f> objectPoints;

    switch (detectionParams_->patternType())
    {
        case BoardPattern::CHESSBOARD:
            objectPoints = generateChessboardObjectPoints();

            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            objectPoints = generateCirclesObjectPoints();

        default:
            break;
    }

    CvContour boardContour = generateBoardContour(findResult.corners, objectPoints);

    // Solve PnP to get pose (rotation and translation vectors)
    Pose pose;
    cv::Vec3d rvec;

    bool pnpSuccess = cv::solvePnP(
            objectPoints,
            findResult.corners,
            camIntrinsics_.cameraMatrix(),
            camIntrinsics_.distortionModel().coeffs(),
            rvec,
            pose.t,
            false,
            cv::SOLVEPNP_ITERATIVE
        );

    if (!pnpSuccess)
    {
        return Board::poseNotSolved(
            iconicImage,
            patternType,
            patternGeometry,
            std::move(boardContour),
            std::move(findResult.corners),
            std::move(objectPoints)
        );
    }
    
    cv::Rodrigues(rvec, pose.R);   // rotation vector -> 3x3 matrix


    std::vector<CvContour> marksContours;
    switch (patternType)
    {
        case BoardPattern::CHESSBOARD:
            marksContours = generateChessboardMarksContour(findResult.corners);
            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            marksContours = generateCirclesMarksContour(findResult.corners, objectPoints, pose);
            break;

        default:
            break;
    }

    std::vector<cv::Point2f> axes2D = generateAxes2D(objectPoints, pose);

    return Board(
            iconicImage,
            detectionParams_->patternType(),
            patternGeometry,
            std::move(boardContour),
            std::move(marksContours),
            std::move(findResult.corners),
            std::move(objectPoints),
            std::move(pose),
            std::move(axes2D)
        );
}

Board Detector::findArucoBasedBoard(const CvImage& iconicImage)
{
    cv::Mat mat;

    if (iconicImage.channels() != 1)
        mat = iconicImage.toGray().mat();
    else
        mat = iconicImage.mat();

    const BoardPattern patternType = detectionParams_->patternType();
    std::shared_ptr<PatternParameters::Geometry> patternGeometry;

    FindArucoResult findResult;

    switch (patternType)
    {
        case BoardPattern::ARUCO:
            findResult = findArucoBoard(mat);

            patternGeometry = std::make_shared<ArucoParameters::Geometry>(
                std::static_pointer_cast<ArucoParameters>(detectionParams_)->geometry
            );

            break;

        case BoardPattern::CHARUCO:
            findResult = findCharucoBoard(mat);

            patternGeometry = std::make_shared<CharucoParameters::Geometry>(
                std::static_pointer_cast<CharucoParameters>(detectionParams_)->geometry
            );

            break;

        case BoardPattern::APRIL_TAG:
            findResult = findAprilTagBoard(mat);

            patternGeometry = std::make_shared<AprilTagParameters::Geometry>(
                std::static_pointer_cast<AprilTagParameters>(detectionParams_)->geometry
            );

            break;

        default:
            break;
    }

    if (!findResult.found)
    {
        return Board::notDetected(
            iconicImage,
            patternType,
            patternGeometry
        );
    }

    std::vector<cv::Point3f> objectPoints;
    std::vector<cv::Point2f> imgPoints;

    switch (patternType)
    {
        case BoardPattern::ARUCO:
        {
            auto p = std::static_pointer_cast<ArucoParameters>(detectionParams_);
            const float L = p->geometry.markerLength;

            std::vector<std::vector<cv::Point3f>> boardObjectPoints{
                1,
                {
                    {-L / 2,  L / 2, 0},
                    { L / 2,  L / 2, 0},
                    { L / 2, -L / 2, 0},
                    {-L / 2, -L / 2, 0}
                }
            };


            cv::aruco::Board arucoBoard(
                boardObjectPoints,
                p->geometry.dictionary,
                findResult.markerIds
            );

            arucoBoard.matchImagePoints(
                findResult.markerCorners,
                findResult.markerIds,
                objectPoints,
                imgPoints
            );

            break;
        }

        case BoardPattern::CHARUCO:
        {
            auto p = std::static_pointer_cast<CharucoParameters>(detectionParams_);

            p->geometry.charuco.matchImagePoints(
                findResult.corners,
                findResult.arucoIds,
                objectPoints,
                imgPoints
            );

            break;
        }

        case BoardPattern::APRIL_TAG:
        {
            auto p = std::static_pointer_cast<AprilTagParameters>(detectionParams_);

            p->geometry.aprilTag.matchImagePoints(
                findResult.markerCorners,
                findResult.markerIds,
                objectPoints,
                imgPoints
            );

            break;
        }

        default:
            break;
    }
   
    if (imgPoints.size() < 4)
    {
        return Board::notDetected(
            iconicImage,
            patternType,
            patternGeometry
        );
    }

    CvContour boardContour = generateBoardContour(imgPoints, objectPoints);

    // Solve PnP to get pose (rotation and translation vectors)
    Pose pose;
    cv::Vec3d rvec;

    bool pnpSuccess = cv::solvePnP(
            objectPoints,
            imgPoints,
            camIntrinsics_.cameraMatrix(),
            camIntrinsics_.distortionModel().coeffs(),
            rvec,
            pose.t,
            false,
            cv::SOLVEPNP_ITERATIVE
        );

    if (!pnpSuccess)
    {
        return Board::poseNotSolved(
            iconicImage,
            patternType,
            patternGeometry,
            std::move(boardContour),
            std::move(imgPoints),
            std::move(objectPoints)
        );
    }

    cv::Rodrigues(rvec, pose.R);   // rotation vector -> 3x3 matrix

    // Marks contours: project the four corners of each detected ArUco marker square.
    std::vector<CvContour> marksContours = generateQuadMarksContour(findResult.markerCorners);


    std::vector<cv::Point2f> axes2D = generateAxes2D(objectPoints, pose);

    return Board(
        iconicImage,
        patternType,
        patternGeometry,
        std::move(boardContour),
        std::move(marksContours),
        std::move(imgPoints),
        std::move(objectPoints),
        std::move(pose),
        std::move(axes2D)
    );
}

Detector::FindBoardResult Detector::findChessboard(const cv::Mat& input) const
{
    auto p = std::static_pointer_cast<ChessboardParameters>(detectionParams_);

    int flags = 0;

    if (p->detection.adaptiveThreshold) flags |= cv::CALIB_CB_ADAPTIVE_THRESH;
    if (p->detection.normalizeImage)    flags |= cv::CALIB_CB_NORMALIZE_IMAGE;
    if (p->detection.filterQuads)       flags |= cv::CALIB_CB_FILTER_QUADS;
    if (p->detection.subpixelAccuracy)  flags |= cv::CALIB_CB_ACCURACY;
    if (p->detection.allowLargerBoards) flags |= cv::CALIB_CB_LARGER;

    switch (p->detection.searchAccuracy)
    {
    case ChessboardParameters::Detection::SearchAccuracy::FAST:
            flags |= cv::CALIB_CB_FAST_CHECK;
            break;
        case ChessboardParameters::Detection::SearchAccuracy::EXHAUSTIVE:
            flags |= cv::CALIB_CB_EXHAUSTIVE;
            break;
        case ChessboardParameters::Detection::SearchAccuracy::BALANCED:
            break;
    }

    Detector::FindBoardResult result;

    result.found = cv::findChessboardCorners(
        input,
        p->getGeometry().patternSize(),
        result.corners,
        flags
    );

    // Refine corner positions with sub-pixel accuarcy
    if (result.found)
    {
        int termCriteria = 0;

        switch (p->refine.type)
        {
        case ChessboardParameters::Refine::TermCriteriaType::COUNT:
            termCriteria = cv::TermCriteria::Type::COUNT;

            break;

        case ChessboardParameters::Refine::TermCriteriaType::EPSILON:
            termCriteria = cv::TermCriteria::Type::EPS;

            break;

        case ChessboardParameters::Refine::TermCriteriaType::BOTH:
            termCriteria = cv::TermCriteria::Type::COUNT + cv::TermCriteria::Type::EPS;

            break;
        }

        cv::cornerSubPix(
            input,
            result.corners,
            p->refine.winSize,
            p->refine.zeroZone,
            {
                termCriteria,
                p->refine.maxCount,
                p->refine.epsilon
            }
        );
    }

	return result;
}

Detector::FindBoardResult Detector::findCircleboard(const cv::Mat& input) const
{
    auto p = std::static_pointer_cast<CircleboardParameters>(detectionParams_);

    int flags = 0;

    if (detectionParams_->patternType() == BoardPattern::SYMMETRIC_CIRCLES)     flags |= cv::CALIB_CB_SYMMETRIC_GRID;
    else                                                                        flags |= cv::CALIB_CB_ASYMMETRIC_GRID;
    if (p->detection.useClustering)                                             flags |= cv::CALIB_CB_CLUSTERING;

    Detector::FindBoardResult result;

    result.found = cv::findCirclesGrid(
        input,
        p->getGeometry().patternSize(),
        result.corners,
        flags
    );

	return result;
}

Detector::FindArucoResult Detector::findArucoBoard(const cv::Mat& input) const
{
    auto p = std::static_pointer_cast<ArucoParameters>(detectionParams_);

    Detector::FindArucoResult result;

    cv::aruco::ArucoDetector arucoDetector(
        p->geometry.dictionary,
        p->detection.arucoDetector,
        p->refine.arucoRefine
    );

    std::vector<std::vector<cv::Point2f>> rejectedCorners;

    arucoDetector.detectMarkers(
        input,
        result.markerCorners,
        result.markerIds,
        rejectedCorners
    );

    result.found = std::find(result.markerIds.begin(), result.markerIds.end(), 0) != result.markerIds.end();

    if (result.found)
    {
        result.corners = { result.markerCorners.at(0) };

        result.markerCorners = { result.markerCorners.at(0) };

        result.markerIds = { result.markerIds.at(0) };
    }

    return result;
}

Detector::FindArucoResult Detector::findCharucoBoard(const cv::Mat& input) const
{
    auto p = std::static_pointer_cast<CharucoParameters>(detectionParams_);

    Detector::FindArucoResult result;

    cv::aruco::CharucoDetector charucoDetector(
        p->geometry.charuco,
        p->detection.charuco,
        p->detection.arucoDetector,
        p->refine.arucoRefine
    );

    charucoDetector.detectBoard(
        input,
        result.corners,
        result.arucoIds,
        result.markerCorners,
        result.markerIds
    );

    result.found = !result.corners.empty();

    return result;
}

Detector::FindArucoResult Detector::findAprilTagBoard(const cv::Mat& input) const
{
    auto p = std::static_pointer_cast<AprilTagParameters>(detectionParams_);

    Detector::FindArucoResult result;

    cv::aruco::ArucoDetector aprilTagDetector(
        p->geometry.aprilTag.getDictionary(),
        p->detection.arucoDetector,
        p->refine.arucoRefine
    );

    std::vector<std::vector<cv::Point2f>> rejectedCorners;

    aprilTagDetector.detectMarkers(
        input,
        result.markerCorners,
        result.markerIds,
        rejectedCorners
    );

    result.found = !result.markerCorners.empty();

    if (result.found)
    {
        aprilTagDetector.refineDetectedMarkers(
            input,
            p->geometry.aprilTag,
            result.markerCorners,
            result.markerIds,
            rejectedCorners
        );
    }

    for (const auto& quad : result.markerCorners)
    {
        for (const auto& pt : quad)
        {
            result.corners.push_back(pt);
        }
    }

    return result;
}

std::vector<cv::Point3f> Detector::generateChessboardObjectPoints() const
{
    if (detectionParams_->patternType() != BoardPattern::CHESSBOARD)
    {
        throw std::runtime_error("Detection parameters type mismatch: expected CHESSBOARD");
    }

    auto p = std::static_pointer_cast<ChessboardParameters>(detectionParams_);

    std::vector<cv::Point3f> objectPoints;

    // Use actual physical dimensions from board description
    // squareSize should be in the same units (typically mm)
    const float spacing = p->geometry.squareSize;
	const cv::Size& patternSize = p->getGeometry().patternSize();

    for (int i = 0; i < patternSize.height; ++i)
    {
        for (int j = 0; j < patternSize.width; ++j)
        {
            objectPoints.emplace_back(j * spacing, i * spacing, 0.0f);
        }
    }

    return objectPoints;
}

std::vector<cv::Point3f> Detector::generateCirclesObjectPoints() const
{
    const BoardPattern& boardPattern = detectionParams_->patternType();

    if (boardPattern != BoardPattern::SYMMETRIC_CIRCLES && boardPattern != BoardPattern::ASYMMETRIC_CIRCLES)
    {
        throw std::runtime_error("Detection parameters type mismatch: expected SYMMETRIC_CIRCLES or ASYMMETRIC_CIRCLES");
    }

    auto p = std::static_pointer_cast<CircleboardParameters>(detectionParams_);

    std::vector<cv::Point3f> objectPoints;

    // Use actual physical dimensions from board description
    // centerDistance should be in the same units (typically mm)
    const float spacing = p->geometry.centerDistance;
	const cv::Size& patternSize = p->getGeometry().patternSize();

    if (boardPattern == BoardPattern::SYMMETRIC_CIRCLES)
    {
        for (int i = 0; i < patternSize.height; ++i)
        {
            for (int j = 0; j < patternSize.width; ++j)
            {
                objectPoints.emplace_back(j * spacing, i * spacing, 0.0f);
            }
        }
    }
    else // ASYMMETRIC_CIRCLES
    {
        for (int i = 0; i < patternSize.height; ++i)
        {
            for (int j = 0; j < patternSize.width; ++j)
            {
                float x = (2 * j + (i % 2)) * spacing;
                float y = i * spacing;
                objectPoints.emplace_back(x, y, 0.0f);
            }
        }
    }

    return objectPoints;
}

CvContour Detector::generateBoardContour(
    const std::vector<cv::Point2f>& imagePoints,
    const std::vector<cv::Point3f>& worldPoints) const
{
    if (imagePoints.size() < 4)
        throw std::runtime_error("Not enough points for homography");

    // 1. World -> 2D (planar board)
    std::vector<cv::Point2f> world2d(worldPoints.size());
    for (size_t i = 0; i < worldPoints.size(); ++i)
    {
        world2d[i] = { worldPoints[i].x, worldPoints[i].y };
    }

    // 2. Homography world -> image
    cv::Mat H = cv::findHomography(world2d, imagePoints, 0, 3.0);   // 3 px reproj threshold

    if (H.empty())
        throw std::runtime_error("Homography estimation failed");

    // 3. Pattern bounding box in world coordinates
    float minX = std::numeric_limits<float>::max(),
        maxX = std::numeric_limits<float>::lowest(),
        minY = minX, maxY = maxX;

    for (const auto& wp : worldPoints)
    {
        minX = std::min(minX, wp.x);
        maxX = std::max(maxX, wp.x);
        minY = std::min(minY, wp.y);
        maxY = std::max(maxY, wp.y);
    }

    // 4. Add the "half feature-size"
    const float marginWorld = computeBoardMargin(detectionParams_->getGeometry());

    minX -= marginWorld;  maxX += marginWorld;
    minY -= marginWorld;  maxY += marginWorld;

    std::vector<cv::Point2f> boardWorldCorners = {
        {minX, minY}, {maxX, minY},
        {maxX, maxY}, {minX, maxY}
    };

    // 5. Project to image
    std::vector<cv::Point2f> boardImageCorners(4);
    cv::perspectiveTransform(boardWorldCorners, boardImageCorners, H);

    return CvContour(std::move(boardImageCorners));
}

std::vector<CvContour> Detector::generateChessboardMarksContour(const std::vector<cv::Point2f>& corners) const
{
    if (corners.size() < 4)
    {
        throw std::runtime_error("Wrong number of corners");
    }

	std::vector<CvContour> marksContours;
    const cv::Size& patternSize = detectionParams_->getGeometry().patternSize();

    // Generate contours for each square/cell in the pattern
    for (int i = 0; i < patternSize.height - 1; ++i)
    {
        for (int j = 0; j < patternSize.width - 1; ++j)
        {
            int idx0 = i * patternSize.width + j;
            int idx1 = idx0 + 1;
            int idx2 = idx0 + patternSize.width + 1;
            int idx3 = idx0 + patternSize.width;

            std::vector<cv::Point2f> square = {
                corners[idx0],
                corners[idx1],
                corners[idx2],
                corners[idx3]
            };

            marksContours.push_back(CvContour(square));
        }
    }

	return marksContours;
}

std::vector<CvContour> Detector::generateCirclesMarksContour(
    const std::vector<cv::Point2f>& centers,
    const std::vector<cv::Point3f>& objectPoints,
    const Pose& pose) const
{
    if (centers.size() != objectPoints.size())
        throw std::runtime_error("Mismatch between detected centers and object points");

    auto p = std::static_pointer_cast<CircleboardParameters>(detectionParams_);

    std::vector<CvContour> marksContours;

    const float realRadius = p->geometry.markDiameter * 0.5f;  // Real-world radius (e.g., in mm)
    static constexpr int segments = 16;  // Number of points for polygon approximation
    static constexpr float CV_PIf = static_cast<float>(CV_PI);

    cv::Matx33d cameraMatrix = camIntrinsics_.cameraMatrix();
    std::vector<double> distCoeffs = camIntrinsics_.distortionModel().coeffs();

    for (size_t i = 0; i < objectPoints.size(); ++i)
    {
        const cv::Point3f& center3D = objectPoints[i];

        // Project just the 3D center to find the perspective-induced offset
        std::vector<cv::Point3f> centerVec = { center3D };
        std::vector<cv::Point2f> projectedCenter;
        cv::projectPoints(centerVec, pose.rvec(), pose.t, cameraMatrix, distCoeffs, projectedCenter);

        // Offset between projected 3D center and actual detected centroid
        cv::Point2f offset = centers[i] - projectedCenter[0];

        // Generate and project circumference points as before
        std::vector<cv::Point3f> circlePoints3D(segments);
        for (int k = 0; k < segments; ++k)
        {
            float theta = 2.0f * CV_PIf * k / segments;
            circlePoints3D[k] = cv::Point3f(
                center3D.x + realRadius * std::cos(theta),
                center3D.y + realRadius * std::sin(theta),
                center3D.z
            );
        }

        std::vector<cv::Point2f> projectedPoints;
        cv::projectPoints(circlePoints3D, pose.rvec(), pose.t, cameraMatrix, distCoeffs, projectedPoints);

        // Apply the offset to re-center the contour on the detected centroid
        for (auto& pt : projectedPoints)
            pt += offset;

        marksContours.push_back(CvContour(projectedPoints));
    }

    return marksContours;
}

std::vector<CvContour> Detector::generateQuadMarksContour(const std::vector<std::vector<cv::Point2f>>& markerCorners) const
{
    std::vector<CvContour> contours;
    contours.reserve(markerCorners.size());

    for (const auto& quad : markerCorners)
        contours.emplace_back(quad);   // quad is already the 4 image-space corners

    return contours;
}

std::vector<cv::Point2f> Detector::generateAxes2D(
    const std::vector<cv::Point3f>& objectPoints,
    const Pose& pose)
{
    if (objectPoints.empty())
        throw std::runtime_error("objectPoints is empty");

    cv::Size patternSize = detectionParams_->getGeometry().patternSize();

    float gridStep = cv::norm(objectPoints[1] - objectPoints[0]);

    // Board span in grid units
    int shorterSide = std::min(patternSize.width, patternSize.height);

    // Axes reach half the shorter board dimension
    float multiplier = static_cast<float>(shorterSide) / 2.f;
    multiplier = multiplier < 1.f ? std::ceil(multiplier) : std::floor(multiplier);

    float axesLength = gridStep * multiplier;

    // 3D centroid of the pattern in world space
    cv::Point3f centroid3D(0.f, 0.f, 0.f);
    for (const auto& p : objectPoints) centroid3D += p;

    centroid3D *= 1.f / static_cast<float>(objectPoints.size());

    std::vector<cv::Point3f> axesPoints3D = {
        centroid3D,
        centroid3D + cv::Point3f{ axesLength, 0.f, 0.f },
        centroid3D + cv::Point3f{ 0.f, axesLength, 0.f },
        centroid3D + cv::Point3f{ 0.f, 0.f, axesLength },
    };

    std::vector<cv::Point2f> axes2D;
    cv::projectPoints(
        axesPoints3D,
        pose.rvec(), pose.t,
        camIntrinsics_.cameraMatrix(),
        camIntrinsics_.distortionModel().coeffs(),
        axes2D
    );

    return axes2D;
}
