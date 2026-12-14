#pragma once
#include <evaluator/EvaluationResult.hpp>
#include <calibration/calibrator/CalibratedRig.hpp>


/**
 * @brief Specialized EvaluationResult for CalibratedRig objects.
 *
 * This alias is used throughout the calibration module to represent the
 * final output of a CalibratedRig in the evaluation pipeline.
 */
using EvaluatedCalibratedRig = EvaluationResult<CalibratedRig>;