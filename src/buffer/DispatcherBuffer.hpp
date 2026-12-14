#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include "Buffer.hpp"


/**
 * @brief Buffered container that integrates with a message dispatcher.
 * @tparam T Type of elements stored in the buffer.
 *
 * Extends Buffer<T> and MessageDispatcherProxy to provide custom eviction
 * behavior for buffered items.
 */
template <typename T>
class DispatcherBuffer : public Buffer<T>, public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a DispatcherBuffer with an optional eviction policy.
     * @param policy Shared pointer to the eviction policy used by the buffer.
     */
    explicit DispatcherBuffer(std::shared_ptr<EvictionPolicy<T>> policy = nullptr);

    ~DispatcherBuffer() = default;

private:
    // Performs immediate eviction and returns the evicted elements.
    std::vector<T> evictNow() override;
};

#include "DispatcherBuffer.inl"