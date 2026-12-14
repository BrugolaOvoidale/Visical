#pragma once
#include "DispatcherBuffer.hpp"
#include "DispatcherBufferMessages.hpp"


template <typename T>
inline DispatcherBuffer<T>::DispatcherBuffer(std::shared_ptr<EvictionPolicy<T>> policy)
    : Buffer<T>(std::move(policy))
{
}

////////////////////////////////////////////////////////////

template<typename T>
inline std::vector<T> DispatcherBuffer<T>::evictNow()
{
    std::vector<T> evicted = Buffer<T>::evictNow();

    if (!evicted.empty())
        publish(MessageBodyP<std::vector<T>>(MSG_EVICTED_ITEMS<T>, std::move(evicted)));

    return evicted;
}
