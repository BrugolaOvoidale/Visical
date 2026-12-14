#pragma once
#include <atomic>


/**
 * @brief Thread-safe utility to generate unique identifiers.
 */
template <typename T = int>
class IdAllocator
{
public:
    /** @brief Allocates a new unique integer. */
    T allocate()
    {
        return ++counter_;
    }

private:
    std::atomic<T> counter_{ 0 };
};

