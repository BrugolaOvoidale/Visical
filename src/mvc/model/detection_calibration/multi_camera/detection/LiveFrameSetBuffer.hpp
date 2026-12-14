#pragma once
#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <vector>
#include <buffer/DispatcherBuffer.hpp>
#include <buffer/DispatcherBufferMessages.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionCommon.hpp>
#include "EvaluatedFrameSetMap.hpp"


/**
 * @brief Time-windowed buffer of live frame sets. When the window evicts
 * frame sets, the owner is told (on the worker) so it can release the results
 * it had pinned in the detectors.
 */
class LiveFrameSetBuffer
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using EvictedHandler = std::function<void(const std::vector<std::shared_ptr<EvaluatedFrameSet>>&)>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    LiveFrameSetBuffer(
        TaskPoster post,
        EvictedHandler onEvicted,
        std::chrono::seconds retention = std::chrono::seconds(1)
    );

    ~LiveFrameSetBuffer();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void push(std::shared_ptr<EvaluatedFrameSet> frameSet);

    std::optional<std::shared_ptr<EvaluatedFrameSet>> find(SyncedFrameSetMetadata::Id id) const;

    std::optional<std::shared_ptr<EvaluatedFrameSet>> latest() const;

    void clear();

private:
    void onEvictedMessage(const MessageP<std::vector<std::shared_ptr<EvaluatedFrameSet>>>& message);

private:
    TaskPoster post_;

    EvictedHandler onEvicted_;

    mutable std::mutex mutex_;
    std::unique_ptr<DispatcherBuffer<std::shared_ptr<EvaluatedFrameSet>>> buffer_;
};
