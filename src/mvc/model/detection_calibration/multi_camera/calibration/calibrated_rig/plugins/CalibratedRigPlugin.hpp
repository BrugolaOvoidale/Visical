#pragma once
#include <evaluator/Plugin.hpp>
#include <calibration/calibrator/CalibratedRig.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>

struct CalibratedRigSequence {
    CalibratedRig rig;
    std::unordered_map<std::string, CalibratedCamera> calibratedCameras;
    std::unordered_map<CameraId, std::string> cameras;
};