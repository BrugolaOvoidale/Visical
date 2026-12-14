#include "Calibrator.hpp"
#include <opencv2/calib3d.hpp>
#include "../Board.hpp"


// Generate the calibrated boards from the calibration result
static std::vector<CalibratedBoard> generateCalibratedBoards(
    const std::vector<Board>& boards,
    const std::vector<std::vector<cv::Point3f>>& objPoints,
    const std::vector<std::vector<cv::Point2f>>& imgPoints,
    const cv::Matx33d& camMatrix,
    const std::vector<double>& distCoeffs,
    std::vector<cv::Vec3d> rvecs,
    std::vector<cv::Vec3d> tvecs)
{
    std::vector<CalibratedBoard> calibratedBoards;
    calibratedBoards.reserve(rvecs.size());

    for (size_t i = 0; i < rvecs.size(); ++i)
    {
        std::vector<cv::Point2f> projectedPoints;
        cv::Vec3d currRvec = std::move(rvecs[i]);
        cv::Vec3d currTvec = std::move(tvecs[i]);
        const std::vector<cv::Point2f>& currImgPts = imgPoints[i];

        cv::projectPoints(
            objPoints[i],
            currRvec,
            currTvec,
            camMatrix,
            distCoeffs,
            projectedPoints
        );

        double sumSqErr = 0.0;
        double maxError = 0.0;

        size_t n = currImgPts.size();
        for (size_t j = 0; j < n; ++j)
        {
            cv::Point2f diff = currImgPts[j] - projectedPoints[j];
            double err = cv::norm(diff);

            sumSqErr += err * err;
            maxError = std::max(maxError, err);
        }

        double RMSerr = std::sqrt(sumSqErr / n); // RMS error

        cv::Matx33d R;
        cv::Rodrigues(std::move(currRvec), R);

        calibratedBoards.push_back(
            CalibratedBoard(
                boards[i],
                { std::move(R), std::move(currTvec) },
                RMSerr,
                maxError
            )
        );
    }

    return calibratedBoards;
}

// Convert to OpenCV flags
static int toOpenCVFlags(
    const CameraIntrinsics& camIntrinsics,
    const CalibrationParameters& calibParams)
{
    int flags = 0;

    // Intrinsic guess
    if (calibParams.useInitialGuess)
    {
        flags |= cv::CALIB_USE_INTRINSIC_GUESS;
    }

    // Principal point
    if (calibParams.ppMode == CalibrationParameters::PrincipalPointMode::FIX_AT_CENTER ||
        calibParams.ppMode == CalibrationParameters::PrincipalPointMode::FIX_AT_INITIAL)
    {
        flags |= cv::CALIB_FIX_PRINCIPAL_POINT;
    }

    // Focal length
    switch (calibParams.focalMode)
    {
    case CalibrationParameters::FocalLengthMode::FIX_ASPECT_RATIO:
        flags |= cv::CALIB_FIX_ASPECT_RATIO;
        break;

    case CalibrationParameters::FocalLengthMode::FIX_BOTH:
        flags |= cv::CALIB_FIX_FOCAL_LENGTH;
        break;

    case CalibrationParameters::FocalLengthMode::OPTIMIZE_BOTH:
        break;
    }

    // Tangential distortion
    switch (calibParams.tangentialMode)
    {
    case CalibrationParameters::TangentialDistortionMode::FIX:
        flags |= cv::CALIB_FIX_TANGENT_DIST;
        break;

    case CalibrationParameters::TangentialDistortionMode::FORCE_ZERO:
        flags |= cv::CALIB_ZERO_TANGENT_DIST;
        break;

    case CalibrationParameters::TangentialDistortionMode::OPTIMIZE:
        break;
    }

    // Radial distortion coefficients
    if (calibParams.fixK1) flags |= cv::CALIB_FIX_K1;
    if (calibParams.fixK2) flags |= cv::CALIB_FIX_K2;
    if (calibParams.fixK3) flags |= cv::CALIB_FIX_K3;
    if (calibParams.fixK4) flags |= cv::CALIB_FIX_K4;
    if (calibParams.fixK5) flags |= cv::CALIB_FIX_K5;
    if (calibParams.fixK6) flags |= cv::CALIB_FIX_K6;

    // Distortion model
    switch (camIntrinsics.distortionModel().type())
    {
        case DistortionModel::Type::RATIONAL:
            flags |= cv::CALIB_RATIONAL_MODEL;
            break;

        case DistortionModel::Type::THIN_PRISM:
            flags |= cv::CALIB_RATIONAL_MODEL;
            flags |= cv::CALIB_THIN_PRISM_MODEL;
            break;

        case DistortionModel::Type::TILTED:
            flags |= cv::CALIB_RATIONAL_MODEL;
            flags |= cv::CALIB_THIN_PRISM_MODEL;
            flags |= cv::CALIB_TILTED_MODEL;
            break;

        case DistortionModel::Type::STANDARD:
            break;
    }

    // Thin prism coefficients
    if (calibParams.fixS1S2S3S4)
    {
        flags |= cv::CALIB_FIX_S1_S2_S3_S4;
    }

    // Tilted model coefficients
    if (calibParams.fixTauXTauY)
    {
        flags |= cv::CALIB_FIX_TAUX_TAUY;
    }

    // Solver type
    switch (calibParams.solver)
    {
        case CalibrationParameters::SolverType::QR:
            flags |= cv::CALIB_USE_QR;
            break;

        case CalibrationParameters::SolverType::LU:
            flags |= cv::CALIB_USE_LU;
            break;

        case CalibrationParameters::SolverType::SVD:
            break;
    }

    return flags;
}

//////////////////////////////////////////////////////

Calibrator::Calibrator(CameraIntrinsics camIntrinsics)
    : camIntrinsics_(std::move(camIntrinsics))
{
}

//////////////////////////////////////////////////////

void Calibrator::validateCalibrationInput(
    const CameraIntrinsics& camIntrinsics,
    const std::vector<Board>& boards)
{
    if (boards.empty())
    {
        throw std::invalid_argument("No boards provided");
    }

    const cv::Size refSize = camIntrinsics.imageSize();

    for (size_t i = 0; i < boards.size(); ++i)
    {
        const Board& board = boards[i];

        if (!board.isDetected())
        {
            throw std::invalid_argument("Board at index " + std::to_string(i) + " is not detected");
        }

        const cv::Size currSize = board.image().size();
        if (currSize != refSize)
        {
            throw std::invalid_argument(
                std::format("Board at index {} has a different image size: expected ({} ; {}), got ({} ; {})", 
                    i, refSize.width, refSize.height, currSize.width, currSize.height)
            );
        }
    }
}

void Calibrator::validateParameters(
    const CameraIntrinsics& camIntrinsics,
    const CalibrationParameters& calibParams)
{
    const DistortionModel::Type distModel = camIntrinsics.distortionModel().type();

    // Validate distortion coefficient fixing
    if ((calibParams.fixK4 || calibParams.fixK5 || calibParams.fixK6) &&
        distModel == DistortionModel::Type::STANDARD)
    {
        throw std::logic_error(
            "Cannot fix k4, k5, or k6 with STANDARD distortion model");
    }

    if (calibParams.fixS1S2S3S4 &&
        distModel != DistortionModel::Type::THIN_PRISM &&
        distModel != DistortionModel::Type::TILTED)
    {
        throw std::logic_error(
            "Cannot fix thin prism coefficients without thin prism model");
    }

    if (calibParams.fixTauXTauY &&
        distModel != DistortionModel::Type::TILTED)
    {
        throw std::logic_error(
            "Cannot fix tilted coefficients without tilted model");
    }
}

void Calibrator::setCameraIntrinsics(CameraIntrinsics camIntrinsics)
{
    camIntrinsics_ = std::move(camIntrinsics);
}

void Calibrator::setCalibrationParameters(CalibrationParameters calibParams)
{
    calibParams_ = std::move(calibParams);
}

CalibratedCamera Calibrator::calibrate(const std::vector<Board>& boards)
{
    validateCalibrationInput(camIntrinsics_, boards);

    validateParameters(camIntrinsics_, calibParams_);

	
	std::vector<std::vector<cv::Point3f>> objPoints;
	std::vector<std::vector<cv::Point2f>> imagePoints;

	for (const auto& b : boards)
	{
		objPoints.push_back(b.objectPoints());
		imagePoints.push_back(b.imagePoints());
	}

	
	cv::Matx33d cameraMatrix = camIntrinsics_.cameraMatrix();
	std::vector<double> distCoeffs = camIntrinsics_.distortionModel().coeffs();
    std::vector<cv::Vec3d> rvecs;
    std::vector<cv::Vec3d> tvecs;

	double reprojErr = cv::calibrateCamera(
		objPoints,
		imagePoints,
		camIntrinsics_.imageSize(),
		cameraMatrix,
		distCoeffs,
		rvecs,
		tvecs,
        toOpenCVFlags(camIntrinsics_, calibParams_)
    );

    std::vector<CalibratedBoard> calibratedBoards = generateCalibratedBoards(
        boards,
        objPoints,
        imagePoints,
        cameraMatrix,
        distCoeffs,
        std::move(rvecs),
        std::move(tvecs)
    );

	return CalibratedCamera(
		std::move(cameraMatrix),
		std::move(distCoeffs),
		std::move(calibratedBoards),
		reprojErr
	);
}
