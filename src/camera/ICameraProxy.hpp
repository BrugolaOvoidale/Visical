#pragma once
#include <camera/ICamera.hpp>
#include <parameter/ParameterOwnerProxy.hpp>


/**
 * @brief Acts as proxy for an ICamera instance. See ICamera for full methods documentation.
 */
class ICameraProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ICameraProxy(const std::shared_ptr<ICamera>& iCam);

    ~ICameraProxy() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    TaskEnqueueResult check();

    TaskEnqueueResult connect();

    void clearBuffer();

    TaskEnqueueResult disconnect();

    TaskEnqueueResult startGrab(int timeout = -1);

    TaskEnqueueResult stopGrab();

    TaskEnqueueResult takeSnapshot(
        std::move_only_function<void(const TaskResultP<std::shared_ptr<const CvImage>>&)> func,
        int timeout = -1
    );

    template<typename Func, typename Class>
    TaskEnqueueResult takeSnapshot(
        Func&& func,
        Class* obj,
        int timeout = -1
    );

    std::shared_ptr<const CvImage> getLatestFrame() const;

    std::vector<std::shared_ptr<const CvImage>> getFramesBuffer() const;

    bool isDetected() const;

    bool isConnected() const;

    bool isGrabbing() const;

    bool disconnectionRequested() const;

    CameraState state() const;

    void setParametersPersistence(bool arePersistent);

    bool areParametersPersistent() const;

    std::shared_ptr<ICameraInfo> getCameraView() const;

    const std::string& interfaceId() const;

    const std::string& serial() const;

    CameraInterface interfaceType() const;

    TaskResultP<AcquisitionMode> acquisitionMode() const;

    /** @brief Gets a proxy of the parameter owner. */
    ParameterOwnerProxy parameterOwner() const;

    /** @brief Gets a proxy of the message dispatcher. */
    MessageDispatcherProxy messageDispatcher() const;

private:
    std::shared_ptr<ICamera> iCam_;
};

#include "ICameraProxy.inl"
