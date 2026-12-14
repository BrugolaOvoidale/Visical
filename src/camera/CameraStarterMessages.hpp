#pragma once
#include <message_bus/types/Message.hpp>
#include <message_bus/MessageTag.hpp>


REGISTER_MESSAGE(Message, MSG_SYNCED_CAMERAS_SUCCESS);

REGISTER_MESSAGE(Message, MSG_SYNCED_CAMERAS_FAIL);
