#pragma once
#include <calibration/CameraIntrinsics.hpp>
#include <message_bus/MessageTag.hpp>
#include <message_bus/types/MessageP.hpp>


REGISTER_MESSAGE(MessageP<CameraIntrinsics>, MSG_BUILT_CAMERA_INTRINSICS);