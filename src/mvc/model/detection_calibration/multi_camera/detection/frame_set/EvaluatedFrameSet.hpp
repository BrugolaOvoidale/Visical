#pragma once
#include <evaluator/EvaluationResult.hpp>


// Forward declarations
class DetectionFrameSetResult;


/**
 * @brief Specialized EvaluationResult for DetectionFrameSetResult objects.
 *
 * This alias is used throughout the calibration module to represent the
 * final output of a frame set in the evaluation pipeline.
 */
using EvaluatedFrameSet = EvaluationResult<std::shared_ptr<DetectionFrameSetResult>>;
