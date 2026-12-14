#pragma once
#include <unordered_map>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionResult.hpp>


// Forward declarations
class FrameSetMetadata;


/**
 * @brief Represents a detection result sourced from a frame set.
 * It assumes that every detection results came from the same frame set and source.
 */
class DetectionFrameSetResult
{
public:
    DetectionFrameSetResult(
        const std::shared_ptr<FrameSetMetadata>& meta,
        std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results,
        DetectionResult::Source source
    );

    ~DetectionFrameSetResult() = default;

    /** @brief Returns the source type. */
    DetectionResult::Source source() const;

    /** @brief Returns the id of the frame set. */
    const std::shared_ptr<FrameSetMetadata>& frameSetMetadata() const;

    /** @brief Returns the frame set. */
    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet() const;

    /** @brief Returns true if at least one camera has seen the board. */
    bool isDetected() const;

    /** @brief Returns the point in time when the object was created. */
    const std::chrono::steady_clock::time_point& timestamp() const;

private:
    std::shared_ptr<FrameSetMetadata> frameSetMeta_;

    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results_;

    DetectionResult::Source source_;

    std::chrono::steady_clock::time_point timestamp_;
};
