#include "CalibratedRig.hpp"


CalibratedRig::Camera::Camera(
	double rmsError,
	Pose pose)
	: connected_(true),
	rmsError_(rmsError),
	pose_(std::move(pose))
{
}

CalibratedRig::Camera CalibratedRig::Camera::unconneted()
{
	Camera a;
	a.connected_ = false;
	a.rmsError_ = -1.0;

	return a;
}

bool CalibratedRig::Camera::isConnected() const
{
	return connected_;
}

double CalibratedRig::Camera::rmsError() const
{
	return rmsError_;
}

const Pose& CalibratedRig::Camera::pose() const
{
	return pose_;
}


///////////////////////////////////////////////////


CalibratedRig::CalibratedRig(
	CameraId referenceCamera,
	double reprojErr,
	std::map<FrameSetId, CalibratedFrameSet> frameSets,
	std::map<CameraId, Camera> cameras)
	: referenceCamera_(referenceCamera),
	reprojErr_(reprojErr),
	frameSets_(std::move(frameSets)),
	cameras_(std::move(cameras))
{
}

///////////////////////////////////////////////////

CameraId CalibratedRig::referenceCamera() const
{
	return referenceCamera_;
}

double CalibratedRig::reprojectionError() const
{
	return reprojErr_;
}

const std::map<FrameSetId, CalibratedFrameSet>& CalibratedRig::frameSets() const
{
	return frameSets_;
}

const std::map<CameraId, CalibratedRig::Camera>& CalibratedRig::cameras() const
{
	return cameras_;
}

std::vector<FrameSetId> CalibratedRig::droppedFrames() const
{
	std::vector<FrameSetId> out;
	for (const auto& [id, s] : frameSets_) if (s.isDropped()) out.push_back(id);

	return out;
}

std::vector<CameraId> CalibratedRig::unconnectedCameras() const
{
	std::vector<CameraId> out;
	for (const auto& [id, c] : cameras_) if (!c.isConnected()) out.push_back(id);

	return out;
}
