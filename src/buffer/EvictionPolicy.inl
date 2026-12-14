#pragma once
#include "EvictionPolicy.hpp"
#include <UtilityFunctions.hpp>


template<typename T>
CountLimitPolicy<T>::CountLimitPolicy(size_t maxSize)
	: maxSize_(maxSize)
{
}

//////////////////////////////////////////////////

template<typename T>
inline std::vector<T> CountLimitPolicy<T>::evict(std::deque<T>& buffer) const
{
    const size_t bufferSize = buffer.size();

    if (bufferSize <= maxSize_)
        return {};

    const size_t toEvict = bufferSize - maxSize_;

    std::vector<T> evicted;
    evicted.reserve(toEvict);

    for (size_t i = 0; i < toEvict; ++i)
    {
        evicted.push_back(std::move(buffer.front()));
        buffer.pop_front();
    }

    return evicted;
}


//////////////////////////////////////////////////
//////////////////////////////////////////////////


template<typename T, typename Clock>
TimeWindowPolicy<T, Clock>::TimeWindowPolicy(
    Duration retention,
    TimestampFn getTimestamp)
    : retention_(retention),
    getTimestamp_(std::move(getTimestamp))
{
}

//////////////////////////////////////////////////

template<typename T, typename Clock>
inline std::vector<T> TimeWindowPolicy<T, Clock>::evict(std::deque<T>& buffer) const
{
    std::vector<T> evicted;

    const auto cutoff = Clock::now() - retention_;

    while (!buffer.empty() && getTimestamp_(buffer.front()) < cutoff)
    {
        evicted.push_back(std::move(buffer.front()));

        buffer.pop_front();
    }

    return evicted;
}


//////////////////////////////////////////////////
//////////////////////////////////////////////////

template<typename T>
inline void CompositeEvictionPolicy<T>::addPolicy(std::unique_ptr<EvictionPolicy<T>> policy)
{
    policies_.push_back(std::move(policy));
}

template<typename T>
inline std::vector<T> CompositeEvictionPolicy<T>::evict(std::deque<T>& buffer) const
{
    std::vector<T> evicted;

    for (const auto& policy : policies_)
    {
		std::vector<T> policyEvicted = policy->evict(buffer);

		UtilityFunctions::moveInto(policyEvicted, evicted);
    }

    return evicted;
}