#include "CalibratedFrameSet.hpp"
#include <stdexcept>
#include "../Board.hpp"


CalibratedFrameSet::CalibratedFrameSet(
	std::unordered_map<CameraId, Board> frameSet,
	double RMSerror,
	Pose pose)
{
	if (frameSet.empty())
		throw std::invalid_argument("Cannot create a calibrated frame-set with an empty set");

	frameSet_ = std::move(frameSet);
	RMSerror_ = RMSerror;
	pose_ = std::move(pose);
	dropped_ = false;
}

////////////////////////////////////////////////

CalibratedFrameSet CalibratedFrameSet::dropped(std::unordered_map<CameraId, Board> frameSet)
{
	if (frameSet.empty())
		throw std::invalid_argument("Cannot create a calibrated frame-set with an empty set");

	CalibratedFrameSet fs;

	fs.frameSet_ = std::move(frameSet);
	fs.RMSerror_ = -1.0;
	fs.dropped_ = true;

	return fs;
}

////////////////////////////////////////////////

const std::unordered_map<CameraId, Board>& CalibratedFrameSet::frameSet() const
{
	return frameSet_;
}

double CalibratedFrameSet::RMSerror() const
{
	return RMSerror_;
}

bool CalibratedFrameSet::isDropped() const
{
	return dropped_;
}

const Pose& CalibratedFrameSet::pose() const
{
	return pose_;
}
