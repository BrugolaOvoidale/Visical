#pragma once
#include <message_bus/types/MessageP.hpp>
#include <message_bus/types/MessageTask.hpp>
#include <message_bus/MessageTag.hpp>
#include "frame_set/EvaluatedFrameSet.hpp"
#include "frame_set_sequence/EvaluatedFrameSetSequence.hpp"


// Frame set from files task
REGISTER_MESSAGE(MessageTask, MSG_SET_FROM_IMAGES);
/////////////////////////////////////////////////////////////////////////////////////////////

// Frame set from live task
REGISTER_MESSAGE(MessageTask, MSG_SET_FROM_LIVE);
/////////////////////////////////////////////////////////////////////////////////////////////

// Frame set stored in persistent storage
REGISTER_MESSAGE(MessageP<EvaluatedFrameSetMap::Entry> , MSG_FRAME_SET_STORED);
/////////////////////////////////////////////////////////////////////////////////////////////

// Frame set in storage update task
REGISTER_MESSAGE(MessageTask, MSG_FRAME_SET_UPDATE);
/////////////////////////////////////////////////////////////////////////////////////////////

// Frame set in storage updated
REGISTER_MESSAGE(MessageP<EvaluatedFrameSetMap::Entry> , MSG_FRAME_SET_UPDATED);
/////////////////////////////////////////////////////////////////////////////////////////////

// Frame set in storage removed
REGISTER_MESSAGE(MessageP<EvaluatedFrameSetMap::Entry> , MSG_FRAME_SET_REMOVED);
/////////////////////////////////////////////////////////////////////////////////////////////

// Board sequence re-evaluate by board sequence check
REGISTER_MESSAGE(MessageP<std::shared_ptr<EvaluatedFrameSetSequence>>, MSG_FRAME_SET_SEQUENCE_REEVALUATED);
////////////////////////////////////////////////////////////////////