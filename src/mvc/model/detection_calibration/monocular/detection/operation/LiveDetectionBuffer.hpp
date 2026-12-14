#pragma once
#include <chrono>
#include <mutex>
#include <unordered_map>
#include <buffer/Buffer.hpp>
#include "IDetectionEvents.hpp"


/** @brief A live detection result with the frame it came from. */
struct LiveEntry
{
    std::shared_ptr<DetectionResult> detection;
    std::shared_ptr<const CvImage> image;
};

/**
 * @brief Volatile, time-windowed buffer of live results, plus a "pinned" set that
 * is exempt from eviction.
 *
 * Keeps the persistent repository free of transient live frames: a result only
 * enters the repository when it is promoted (see DetectionModel::promoteToSnapshot).
 */
class LiveDetectionBuffer
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit LiveDetectionBuffer(
        const std::shared_ptr<IDetectionEvents>& events,
        std::chrono::seconds retention = std::chrono::seconds(1)
    );

    ~LiveDetectionBuffer();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void push(
        const std::shared_ptr<DetectionResult>& result,
        const std::shared_ptr<const CvImage>& image
    );

    /** @brief Looks in the pinned set first, then in the time window. */
    std::optional<LiveEntry> find(DetectionResult::Id id) const;

    /** @returns the most recent result, or nullptr. */
    std::shared_ptr<DetectionResult> latest() const;

    /** @returns true if the frame is (now) pinned. */
    bool pin(DetectionResult::Id id);

    void unpin(DetectionResult::Id id);

    /** @brief Drops the time-window content, keeps the pins. */
    void clearBuffer();

    /** @brief Drops everything, pins included. */
    void clearAll();

private:
    std::shared_ptr<IDetectionEvents> events_;

    mutable std::mutex mutex_;

    std::unique_ptr<Buffer<LiveEntry>> buffer_;

    std::unordered_map<DetectionResult::Id, LiveEntry> pinned_;
};
