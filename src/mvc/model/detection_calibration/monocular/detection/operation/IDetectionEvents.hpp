#pragma once
#include <cv/CvImage.hpp>
#include "DetectionCommon.hpp"
#include "board_sequence/EvaluatedBoardSequence.hpp"

/**
 * @brief Outbound notifications of the detection step.
 *
 * Components never talk to the message bus directly: they report what happened
 * through this interface, and the model (the only publisher) translates each
 * call into the proper message. This keeps every component free of the
 * messaging/logging base classes and trivially mockable in tests.
 */
class IDetectionEvents
{
public:
    virtual ~IDetectionEvents() = default;

    // Persistent results
    virtual void boardStored(const DetectionMap::Entry& entry) = 0;
    virtual void boardUpdated(const DetectionMap::Entry& entry) = 0;
    virtual void boardRemoved(const DetectionMap::Entry& entry) = 0;
    virtual void allBoardsRemoved() = 0;

    // Live results / sequence / session
    virtual void liveBoardStored(const std::shared_ptr<DetectionResult>& result) = 0;
    virtual void sequenceReevaluated(const std::shared_ptr<EvaluatedBoardSequence>& sequence) = 0;
    virtual void sessionCleared() = 0;

    // Live acquisition task lifecycle
    virtual void liveTaskPending() = 0;
    virtual void liveTaskStarted() = 0;
    virtual void liveTaskSucceeded() = 0;
    virtual void liveTaskRejected(TaskEnqueueResult reason) = 0;
    virtual void snapshotTaskRejected(TaskEnqueueResult reason) = 0;
};
