#pragma once
#include <object_registry/ObjectRegistry.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>


//Forward declarations
class DetectionFrameSetResult;


/**
 * @brief Specialization of ObjectRegistry for DetectionFrameSetResult objects.
 *
 * Maps DetectionFrameSetResult objects using an Internal registry index.
 *
 */
using FrameSetMap = ObjectRegistry<std::shared_ptr<DetectionFrameSetResult>>;