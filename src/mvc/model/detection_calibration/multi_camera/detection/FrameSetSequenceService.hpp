#pragma once
#include <atomic>
#include <shared_mutex>
#include <evaluator/Evaluator.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionCommon.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/FrameSetSequencePlugin.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/EvaluatedFrameSetSequence.hpp>
#include "FrameSetRepository.hpp"


/** @brief Evaluates the whole set of frame sets (against the rig calibration) and keeps the latest result. */
class FrameSetSequenceService
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    FrameSetSequenceService(
        std::shared_ptr<Evaluator<RigSequence>> evaluator,
        const std::shared_ptr<FrameSetRepository>& repository,
        const std::shared_ptr<DetectorPool>& pool,
        SharedObject<Rig> rig,
        const std::shared_ptr<IMultiCameraEvents>& events,
        TaskPoster post
    );

    ~FrameSetSequenceService();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    std::shared_ptr<EvaluatedFrameSetSequence> latest() const;

    /** @brief The frame-set list changed: the next single-check update must be a full evaluation. */
    void invalidate();

    // Synchronous (call from the worker)
    std::shared_ptr<EvaluatedFrameSetSequence> reEvaluateAll();
    std::shared_ptr<EvaluatedFrameSetSequence> reEvaluate(const std::string& pluginId);

    /** @brief Evaluates "repository + candidate" without storing anything. */
    std::shared_ptr<EvaluatedFrameSetSequence> evaluateWithCandidate(const std::shared_ptr<EvaluatedFrameSet>& candidate) const;

    /** @brief Stores 'evaluation' as the latest one and notifies it. */
    void store(const std::shared_ptr<EvaluatedFrameSetSequence>& evaluation);

    // Asynchronous (posts to the worker)
    void scheduleReEvaluateAll();
    void scheduleReEvaluate(const std::string& pluginId);

private:
    std::shared_ptr<EvaluatedFrameSetSequence> evaluateRepository() const;

private:
    std::shared_ptr<Evaluator<RigSequence>> evaluator_;

    std::shared_ptr<FrameSetRepository> repository_;

    std::shared_ptr<DetectorPool> detectorPool_;

    SharedObject<Rig> rig_;

    std::shared_ptr<IMultiCameraEvents> events_;

    TaskPoster post_;

    std::atomic<bool> invalid_{ false };

    mutable std::shared_mutex mutex_;
    std::shared_ptr<EvaluatedFrameSetSequence> latest_;
};
