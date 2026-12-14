#pragma once
#include <message_bus/types/MessageP.hpp>
#include <message_bus/MessageTag.hpp>


// Frame set from files task
template<typename T>
REGISTER_MESSAGE(MessageP<std::vector<T>>, MSG_EVICTED_ITEMS);
/////////////////////////////////////////////////////////////////////////////////////////////