#pragma once
#include "ICameraDefs.hpp"
#include "CameraState.hpp"


// Forward declarations
class ParameterOwnerInfo;


/**
 * @brief Abstract base class representing a generic read-only interface for a Camera.
 */
class ICameraInfo
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ICameraInfo() = default;

    virtual ~ICameraInfo() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    virtual std::shared_ptr<ParameterOwnerInfo> getParameterOwnerView() const = 0;

    virtual bool isDetected() const = 0;

    virtual bool isConnected() const = 0;

    virtual bool isGrabbing() const = 0;

    virtual bool disconnectionRequested() const = 0;

    virtual CameraState state() const = 0;

    virtual bool areParametersPersistent() const = 0;

    virtual const std::string& interfaceId() const = 0;

    virtual const std::string& serial() const = 0;

    virtual CameraInterface interfaceType() const = 0;
};
