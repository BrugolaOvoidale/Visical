#pragma once
#include "Buffer.hpp"


template <typename T>
Buffer<T>::Buffer(std::shared_ptr<EvictionPolicy<T>> policy)
    : policy_(std::move(policy))
{
}

////////////////////////////////////////////////////////////

template <typename T>
inline void Buffer<T>::push(T item)
{
    data_.push_back(std::move(item));

    evictNow();
}

template <typename T>
inline size_t Buffer<T>::size()
{
    evictNow();

    return data_.size();
}

template <typename T>
inline bool Buffer<T>::empty()
{
    evictNow();

    return data_.empty();
}

template <typename T>
inline std::optional<T> Buffer<T>::front()
{
    evictNow();

    if (data_.empty())
        return std::nullopt;

    return data_.front();
}

template <typename T>
inline std::optional<T> Buffer<T>::back()
{
    evictNow();

    if (data_.empty())
		return std::nullopt;

    return data_.back();
}

template<typename T>
inline void Buffer<T>::clear()
{
    data_.clear();
}

template<typename T>
inline std::vector<T> Buffer<T>::items()
{
    evictNow();

    return { data_.begin(), data_.end() };
}

////////////////////////////////////////////////////////////

template<typename T>
inline std::vector<T> Buffer<T>::evictNow()
{
    if (!policy_)
        return std::vector<T>{};

    return policy_->evict(data_);
}
