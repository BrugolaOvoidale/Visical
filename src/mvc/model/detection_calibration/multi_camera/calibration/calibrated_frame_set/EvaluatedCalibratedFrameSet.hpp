#pragma once
#include <evaluator/EvaluationResult.hpp>
#include <calibration/calibrator/CalibratedRig.hpp>


/**
 * @brief Specialized EvaluationResult for CalibratedFrameSet objects.
 *
 * This alias is used throughout the calibration module to represent the
 * final output of a calibrated frame-set in the evaluation pipeline.
 */
using EvaluatedCalibratedFrameSet = EvaluationResult<CalibratedFrameSet>;