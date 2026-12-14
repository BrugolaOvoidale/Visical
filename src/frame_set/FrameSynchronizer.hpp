#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include <buffer/Buffer.hpp>
#include <camera/ICameraProxy.hpp>
#include "FrameSet.hpp"


// Forward declarations
class CvImage;


/**
 * @brief Synchronizes frames across multiple cameras within a time tolerance.
 *
 * Runs a background worker thread to inspect camera buffers, match frames
 * closest to a reference timestamp within the configured tolerance, and push
 * synchronized frame sets into an output buffer.
 */
class FrameSynchronizer : public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a frame synchronizer with a timestamp matching tolerance.
     * @param tolerance Maximum allowed time difference when matching frames.
     */
    FrameSynchronizer(std::chrono::nanoseconds tolerance = std::chrono::milliseconds(50));

    ~FrameSynchronizer() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Updates the timestamp matching tolerance.
     * @param tolerance New maximum allowed time difference for synchronization.
     */
    void setTolerance(std::chrono::nanoseconds tolerance);

    /** @brief Returns the current timestamp matching tolerance. */
    std::chrono::nanoseconds getTolerance() const;

    /**
     * @brief Starts frame synchronization for the given cameras.
     * @param cameras Camera proxies providing frames to synchronize.
     */
    void start(std::vector<ICameraProxy> cameras);

    /** @brief Stops frame synchronization and joins the worker thread. */
    void stop();

    /** @brief Returns the buffer containing synchronized frame sets. */
    Buffer<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>> buffer() const;

    /** @brief Clears all synchronized frame sets from the output buffer. */
    void clearBuffer();

private:
    // Worker loop that pulls and synchronizes camera frames until stopped.
    void run();

    // Snapshots current buffered frames keyed by camera identifier.
    std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>> peakBuffers() const;

    // Returns true if every camera entry in the snapshot has at least one frame.
    bool allNonEmpty(const std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>>& buffers) const;

    // Selects the reference timestamp used to align frames across cameras.
    std::chrono::steady_clock::time_point pickReferenceTimepoint(const std::unordered_map<std::string, std::vector<std::shared_ptr<const CvImage>>>& buffers) const;

    // Finds the frame closest to reference within tolerance, or nullptr if none match.
    std::shared_ptr<const CvImage> findClosestWithinTolerance(
        const std::vector<std::shared_ptr<const CvImage>>& buffers,
        std::chrono::steady_clock::time_point reference
    ) const;

private:
    // Background thread for frame synchronization.
    Thread worker_;

    // Output buffer storing synchronized frame sets.
    Buffer<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>> buffer_;

    // Timestamp of the previously chosen reference point.
    std::chrono::steady_clock::time_point lastReference_;

    // Maximum allowed timestamp delta when matching frames.
    std::atomic<std::chrono::nanoseconds> tolerance_;

    // Camera proxies being synchronized.
    std::vector<ICameraProxy> cameras_;

    // Atomic flag indicating whether the synchronizer loop is active.
    std::atomic<bool> isRunning_{ false };
};