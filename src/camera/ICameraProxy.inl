#pragma once
#include "ICameraProxy.hpp"


template<typename Func, typename Class>
inline TaskEnqueueResult ICameraProxy::takeSnapshot(
    Func&& func,
    Class* obj,
    int timeout)
{
    return iCam_->takeSnapshot(func, obj, timeout);
}