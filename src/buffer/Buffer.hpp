#pragma once
#include "EvictionPolicy.hpp"


/**
 * @brief Generic buffer storing elements with optional eviction policy support.
 *
 * Manages a double-ended queue of items and optionally delegates eviction
 * handling to an EvictionPolicy instance.
 * Every method call will first apply the eviction policy.
 * @tparam T Element type stored in the buffer.
 */
template <typename T>
class Buffer
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a buffer with an optional eviction policy.
     * @param policy Shared pointer to the eviction policy, or nullptr for none.
     */
    explicit Buffer(std::shared_ptr<EvictionPolicy<T>> policy = nullptr);

    ~Buffer() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Adds an item to the buffer.
     * @param item Item to insert.
     */
    void push(T item);

    /** @brief Returns the number of elements currently in the buffer. */
    size_t size();

    /** @brief Returns true if the buffer contains no elements. */
    bool empty();

    /** @brief Returns the front element if available, or std::nullopt if empty. */
    std::optional<T> front();

    /** @brief Returns the back element if available, or std::nullopt if empty. */
    std::optional<T> back();

    /** @brief Removes all elements from the buffer. */
    void clear();

    /** @brief Returns a copy of all elements currently in the buffer. */
    std::vector<T> items();

protected:
    /**
     * @brief Performs an immediate eviction according to the configured policy.
     * @return Vector of evicted elements.
     */
    virtual std::vector<T> evictNow();

private:
    // Underlying storage for buffered elements.
    std::deque<T> data_;

    // Optional policy controlling element eviction.
    std::shared_ptr<EvictionPolicy<T>> policy_;
};

#include "Buffer.inl"