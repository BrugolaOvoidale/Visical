#pragma once
#include <parameter/ParameterOwner.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>
#include "DetectionCommon.hpp"

/**
 * @brief Turns the board geometry + the user-tunable parameters into the
 * PatternParameters consumed by the Detector. Stateless.
 */
class PatternParametersBuilder
{
public:
    /** @brief Never throws; failures come back as a failed TaskResultP. */
    static TaskResultP<std::shared_ptr<PatternParameters>> build(
        const BoardGeometryConfiguration& geometry,
        const ParameterOwner& parameters
    );
};
