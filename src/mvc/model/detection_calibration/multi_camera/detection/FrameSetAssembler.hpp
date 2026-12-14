#pragma once
#include <evaluator/Evaluator.hpp>
#include "DetectionFrameSetResult.hpp"
#include "EvaluatedFrameSetMap.hpp"
#include "FrameSetCollector.hpp"


// Forward declarations
class DetectorPool;


/**
 * @brief Builds and evaluates EvaluatedFrameSets.
 *
 * metadata + per-camera results -> DetectionFrameSetResult -> evaluate.
 */
class FrameSetAssembler
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using FrameSetEvaluator = Evaluator<std::shared_ptr<DetectionFrameSetResult>>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit FrameSetAssembler(
        std::shared_ptr<FrameSetEvaluator> evaluator,
        std::shared_ptr<DetectorPool> pool
    );

    ~FrameSetAssembler();


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    std::shared_ptr<EvaluatedFrameSet> evaluate(const std::shared_ptr<DetectionFrameSetResult>& result) const;

    /** @brief Same set with one camera's result replaced (or added), re-evaluated. */
    std::shared_ptr<EvaluatedFrameSet> withCamera(
        const std::shared_ptr<EvaluatedFrameSet>& base,
        const std::string& cameraId,
        const std::shared_ptr<DetectionResult>& result
    ) const;

    /** @brief Same set without one camera, re-evaluated. @returns nullptr if no camera is left. */
    std::shared_ptr<EvaluatedFrameSet> withoutCamera(
        const std::shared_ptr<EvaluatedFrameSet>& base,
        const std::string& cameraId
    ) const;

    /** @brief Re-evaluates a set with all checks. */
    std::shared_ptr<EvaluatedFrameSet> reEvaluate(const std::shared_ptr<EvaluatedFrameSet>& set) const;

    /** @brief Re-evaluates a set running a single check. */
    std::shared_ptr<EvaluatedFrameSet> reEvaluate(
        const std::shared_ptr<EvaluatedFrameSet>& set,
        const std::string& pluginId
    ) const;

private:
    std::shared_ptr<FrameSetEvaluator> evaluator_;

    std::shared_ptr<DetectorPool> detectorPool_;
};
