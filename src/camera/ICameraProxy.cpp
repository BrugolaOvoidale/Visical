#include "ICameraProxy.hpp"


ICameraProxy::ICameraProxy(const std::shared_ptr<ICamera>& iCam)
    : iCam_(iCam)
{
    if (!iCam)
    {
        throw std::runtime_error("iCam is nullptr");
    }
}

///////////////////////////////////////////////////////////////////////////////////////

TaskEnqueueResult ICameraProxy::check()
{
    return iCam_->check();
}

TaskEnqueueResult ICameraProxy::connect()
{
    return iCam_->connect();
}

void ICameraProxy::clearBuffer()
{
    iCam_->clearBuffer();
}

TaskEnqueueResult ICameraProxy::disconnect()
{
    return iCam_->disconnect();
}

TaskEnqueueResult ICameraProxy::startGrab(int timeout)
{
    return iCam_->startGrab(timeout);
}

TaskEnqueueResult ICameraProxy::stopGrab()
{
    return iCam_->stopGrab();
}

TaskEnqueueResult ICameraProxy::takeSnapshot(
    std::move_only_function<void(const TaskResultP<std::shared_ptr<const CvImage>>&)> func,
    int timeout)
{
    return iCam_->takeSnapshot(std::move(func), timeout);
}

std::shared_ptr<const CvImage> ICameraProxy::getLatestFrame() const
{
    return iCam_->getLatestFrame();
}


std::vector<std::shared_ptr<const CvImage>> ICameraProxy::getFramesBuffer() const
{
    return iCam_->getFramesBuffer();
}

std::shared_ptr<ICameraInfo> ICameraProxy::getCameraView() const
{
    return iCam_->getCameraView();
}

bool ICameraProxy::isDetected() const
{
    return iCam_->isDetected();
}

bool ICameraProxy::isConnected() const
{
    return iCam_->isConnected();
}

bool ICameraProxy::isGrabbing() const
{
    return iCam_->isGrabbing();
}

bool ICameraProxy::disconnectionRequested() const
{
    return iCam_->disconnectionRequested();
}

CameraState ICameraProxy::state() const
{
    return iCam_->state();
}

void ICameraProxy::setParametersPersistence(bool arePersistent)
{
    iCam_->setParametersPersistence(arePersistent);
}

bool ICameraProxy::areParametersPersistent() const
{
    return iCam_->areParametersPersistent();
}

const std::string& ICameraProxy::interfaceId() const
{
    return iCam_->interfaceId();
}

const std::string& ICameraProxy::serial() const
{
    return iCam_->serial();
}

CameraInterface ICameraProxy::interfaceType() const
{
    return iCam_->interfaceType();
}

TaskResultP<AcquisitionMode> ICameraProxy::acquisitionMode() const
{
	return iCam_->acquisitionMode();
}

ParameterOwnerProxy ICameraProxy::parameterOwner() const
{
    return ParameterOwnerProxy(iCam_);
}

MessageDispatcherProxy ICameraProxy::messageDispatcher() const
{
    return MessageDispatcherProxy(*std::static_pointer_cast<MessageDispatcherProxy>(iCam_));
}
