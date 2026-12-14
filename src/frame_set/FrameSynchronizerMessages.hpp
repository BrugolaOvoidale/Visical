#pragma once
#include <message_bus/types/MessageP.hpp>
#include <message_bus/MessageTag.hpp>
#include "FrameSet.hpp"


REGISTER_MESSAGE(MessageP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>, MSG_FRAME_SET_READY);
