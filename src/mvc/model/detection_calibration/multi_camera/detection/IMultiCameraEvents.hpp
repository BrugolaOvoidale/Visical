#pragma once
#include <vector>
#include <mvc/model/detection_calibration/common/CalibrationStageModel.hpp>
#include "EvaluatedFrameSetMap.hpp"
#include "frame_set_sequence/EvaluatedFrameSetSequence.hpp"

/**
 * @brief Outbound notifications of the multi-camera detection step.
 *
 * Same idea as the monocular IDetectionEvents: components report what happened,
 * and the model (the only publisher) turns each call into a message/log.
 */
class IMultiCameraEvents
{
public:
    virtual ~IMultiCameraEvents() = default;

    // Frame sets
    virtual void frameSetStored(const EvaluatedFrameSetMap::Entry& entry) = 0;
    virtual void frameSetUpdated(const EvaluatedFrameSetMap::Entry& entry) = 0;
    virtual void frameSetRemoved(const EvaluatedFrameSetMap::Entry& entry) = 0;
    virtual void sequenceReevaluated(const std::shared_ptr<EvaluatedFrameSetSequence>& sequence) = 0;
    virtual void sessionCleared() = 0;

    // "Sets from images" task lifecycle
    virtual void imageSetPending() = 0;
    virtual void imageSetStarted() = 0;
    virtual void imageSetSucceeded() = 0;

    // "Sets from live" task lifecycle
    virtual void liveSetPending() = 0;
    virtual void liveSetStarted() = 0;
    virtual void liveSetSucceeded() = 0;
    virtual void liveSetFailed(const Log& reason) = 0;
    virtual void liveSetRejected(const Log& reason) = 0;
};
