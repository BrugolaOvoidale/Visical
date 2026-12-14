#pragma once
#include "MultiCameraCalibrationResult.hpp"
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModelMessages.hpp>


// Calibrate rig
REGISTER_MESSAGE(MessageTaskP<MultiCameraCalibrationResult>, MSG_CALIBRATE_RIG);

//
REGISTER_MESSAGE(MessageP<std::vector<EvaluatedCalibratedFrameSetEntry>>, MSG_CALIB_FRAME_SET_REEVALUATION);

//
REGISTER_MESSAGE(MessageP<EvaluatedCalibratedRig>, MSG_CALIB_RIG_REEVALUATION);