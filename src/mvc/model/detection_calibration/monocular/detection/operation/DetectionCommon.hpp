#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <mvc/model/detection_calibration/common/CalibrationStageModel.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include "DetectionMap.hpp"
#include "DetectionModelMessages.hpp"

class PatternParameters;

/** @brief Defines the source of the detection data. */
enum class DetectionSessionType
{
    NONE,       ///< No detection session.
    FILE,       ///< Processing images from disk.
    CAMERA      ///< Processing images from a camera (live stream, snapshot or synced frame).
};

/**
 * @brief Immutable snapshot of everything a detection needs to know about the current session.
 *
 * It is replaced as a whole (never mutated), so worker threads can grab a
 * shared_ptr once and use it without any locking.
 */
struct DetectionSessionConfig
{
    std::string cameraId;
    CameraIntrinsics intrinsics;
    std::shared_ptr<const PatternParameters> pattern;
};

/** @brief Posts a unit of work to the model's worker thread. */
using TaskPoster = std::function<void(std::function<void()>)>;
