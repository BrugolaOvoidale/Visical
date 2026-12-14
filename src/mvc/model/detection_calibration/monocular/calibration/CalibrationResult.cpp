#include "CalibrationResult.hpp"


CalibrationResult::CalibrationResult(
	std::string cameraId,
	EvaluatedCalibratedCamera evalCamModel,
	std::vector<EvaluatedCalibratedBoardEntry> evalCalibBoards,
	CameraIntrinsics usedCameraIntrinsics)
	: cameraId_(std::move(cameraId)),
	evalCamModel_(std::move(evalCamModel)),
	evalCalibBoards_(std::move(evalCalibBoards)),
	usedCameraIntrinsics_(std::move(usedCameraIntrinsics))
{
}

////////////////////////////////////////

const std::string& CalibrationResult::cameraId() const
{
    return cameraId_;
}

const EvaluatedCalibratedCamera& CalibrationResult::evaluatedCalibratedCamera() const
{
	return evalCamModel_;
}

const std::vector<EvaluatedCalibratedBoardEntry>& CalibrationResult::evaluatedBoards() const
{
    return evalCalibBoards_;
}

const CameraIntrinsics& CalibrationResult::usedCameraIntrinsics() const
{
	return usedCameraIntrinsics_;
}