#pragma once
#include <evaluator/Plugin.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>
#include "../../DetectionFrameSetResult.hpp"


struct RigSequence {
    std::vector<std::shared_ptr<DetectionFrameSetResult>> frameSets;
    std::unordered_map<std::string, CalibratedCamera> cameras;
};