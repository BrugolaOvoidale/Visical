#include "CalibratedCamera.hpp"
#include "../Board.hpp"


CalibratedCamera::CalibratedCamera(
	const cv::Matx33d& cameraMatrix,
	const DistortionModel& distModel,
	std::vector<CalibratedBoard> calibratedBoards,
	double reprojErr)
	: cameraMatrix_(cameraMatrix),
	distModel_(distModel),
	calibratedBoards_(std::move(calibratedBoards)),
	imageSize_(calibratedBoards_.front().board().image().size()),
	reprojErr_(reprojErr)
{
}

CalibratedCamera::CalibratedCamera(
	const cv::Matx33d& cameraMatrix,
	const DistortionModel& distModel,
	cv::Size imageSize,
	double reprojErr)
	: cameraMatrix_(cameraMatrix),
	distModel_(distModel),
	imageSize_(imageSize),
	reprojErr_(reprojErr)
{
}

///////////////////////////////////////////////////

const cv::Matx33d& CalibratedCamera::cameraMatrix() const
{
	return cameraMatrix_;
}

const DistortionModel& CalibratedCamera::distortionModel() const
{
	return distModel_;
}

cv::Size CalibratedCamera::imageSize() const
{
	return imageSize_;
}

const std::vector<CalibratedBoard>& CalibratedCamera::calibratedBoards() const
{
	return calibratedBoards_;
}

double CalibratedCamera::reprojectionError() const
{
	return reprojErr_;
}