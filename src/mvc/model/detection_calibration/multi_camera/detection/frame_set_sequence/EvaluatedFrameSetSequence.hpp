#pragma once
#include <evaluator/EvaluationResult.hpp>


// Forward declarations
class DetectionFrameSetResult;


using EvaluatedFrameSetSequence = EvaluationResult<std::vector<std::shared_ptr<DetectionFrameSetResult>>>;
