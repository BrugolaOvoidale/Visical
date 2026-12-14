#pragma once
#include <evaluator/EvaluationResult.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>


/**
 * @brief Specialized EvaluationResult for CalibratedCamera objects.
 *
 * This alias is used throughout the calibration module to represent the
 * final output of a CalibratedCamera in the evaluation pipeline.
 */
using EvaluatedCalibratedCamera = EvaluationResult<CalibratedCamera>;