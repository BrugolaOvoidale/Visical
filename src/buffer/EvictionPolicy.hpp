#pragma once
#include <chrono>
#include <deque>
#include <memory>
#include <functional>
#include <vector>


/**
 * @brief Base interface for buffer eviction policies.
 *
 * Implementations inspect a double-ended queue and remove elements
 * considered expired or excess, returning all evicted items.
 * @tparam T Type of elements stored in the buffer.
 */
template <typename T>
class EvictionPolicy
{
public:
    EvictionPolicy() = default;

    virtual ~EvictionPolicy() = default;

    /**
     * @brief Removes expired or excess elements from the buffer.
     * @param buffer Double-ended queue of elements to evaluate and trim.
     * @return Vector of elements removed from the buffer.
     */
    virtual std::vector<T> evict(std::deque<T>& buffer) const = 0;
};


/**
 * @brief Eviction policy that caps the buffer at a maximum element count.
 *
 * Evicts oldest elements from the front of the buffer whenever its size
 * exceeds the configured maximum.
 * @tparam T Type of elements stored in the buffer.
 */
template <typename T>
class CountLimitPolicy : public EvictionPolicy<T>
{
public:
    /**
     * @brief Constructs a count-based eviction policy.
     * @param maxSize Maximum number of elements allowed in the buffer.
     */
    explicit CountLimitPolicy(size_t maxSize);

    ~CountLimitPolicy() = default;

    /**
     * @brief Evicts oldest elements until the buffer size is at most maxSize.
     * @param buffer Double-ended queue of elements to trim.
     * @return Vector of evicted elements.
     */
    std::vector<T> evict(std::deque<T>& buffer) const override;

private:
    // Maximum number of elements retained in the buffer.
    size_t maxSize_;
};


/**
 * @brief Eviction policy that removes elements older than a time window.
 *
 * Uses a timestamp extractor and clock to evict elements whose age exceeds
 * the configured retention duration.
 * @tparam T Type of elements stored in the buffer.
 * @tparam Clock Clock type used to measure retention age.
 */
template <typename T, typename Clock = std::chrono::steady_clock>
class TimeWindowPolicy : public EvictionPolicy<T>
{
public:
    // Duration type matching the selected clock.
    using Duration = typename Clock::duration;

    // Function type extracting a timestamp from an element.
    using TimestampFn = std::function<typename Clock::time_point(const T&)>;

    /**
     * @brief Constructs a time-window eviction policy.
     * @param retention Maximum age an element may reach before eviction.
     * @param getTimestamp Callable returning the timestamp of a given element.
     */
    TimeWindowPolicy(
        Duration retention,
        TimestampFn getTimestamp
    );

    ~TimeWindowPolicy() = default;

    /**
     * @brief Evicts elements older than the configured retention duration.
     * @param buffer Double-ended queue of elements to evaluate and trim.
     * @return Vector of evicted elements.
     */
    std::vector<T> evict(std::deque<T>& buffer) const override;

private:
    // Retention duration before an element is considered expired.
    Duration retention_;

    // Extracts the timestamp used to evaluate element age.
    TimestampFn getTimestamp_;
};


/**
 * @brief Combines multiple eviction policies with AND semantics.
 *
 * An element survives only if every registered policy allows it to remain.
 * Policy order does not affect final survival, only which policy evicts
 * a given element first.
 * @tparam T Type of elements stored in the buffer.
 */
template <typename T>
class CompositeEvictionPolicy : public EvictionPolicy<T>
{
public:
    CompositeEvictionPolicy() = default;

    ~CompositeEvictionPolicy() = default;

    /**
     * @brief Appends a child eviction policy to the composite set.
     * @param policy Ownership of the eviction policy to add.
     */
    void addPolicy(std::unique_ptr<EvictionPolicy<T>> policy);

    /**
     * @brief Applies all child policies to evict elements from the buffer.
     * @param buffer Double-ended queue of elements to evaluate and trim.
     * @return Combined vector of elements evicted across all policies.
     */
    std::vector<T> evict(std::deque<T>& buffer) const override;

private:
    // Ordered list of child eviction policies.
    std::vector<std::unique_ptr<EvictionPolicy<T>>> policies_;
};

#include "EvictionPolicy.inl"