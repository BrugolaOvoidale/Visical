#pragma once
#include "HitTracker.hpp"
#include <stdexcept>
#include <utility>


template<typename T>
inline HitTracker<T>::~HitTracker() = default;

//////////////////////////////////////////////

template<typename T>
inline void HitTracker<T>::setElements(std::vector<T> elements)
{
	clearData();

	doAddElements(std::move(elements));

	stop();
}

template<typename T>
inline void HitTracker<T>::addElements(std::vector<T> elements)
{
	doAddElements(std::move(elements));

	updateDone();
}

template<typename T>
inline const std::vector<T>& HitTracker<T>::getElements() const
{
	return elements_;
}

template<typename T>
inline bool HitTracker<T>::contains(const T& element) const
{
	return slots_.contains(element);
}

template<typename T>
inline void HitTracker<T>::start()
{
	reset();

	resume();
}

template<typename T>
inline void HitTracker<T>::stop()
{
	reset();

	pause();
}

template<typename T>
inline void HitTracker<T>::reset()
{
	struck_.assign(elements_.size(), false);
	struckCount_ = 0;

	for (auto& [value, slot] : slots_)
	{
		slot.next = 0;
	}

	updateDone();
}

template<typename T>
inline void HitTracker<T>::pause()
{
	isActive_ = false;
}

template<typename T>
inline void HitTracker<T>::resume()
{
	isActive_ = true;
}

template<typename T>
inline void HitTracker<T>::clear()
{
	clearData();

	isActive_ = false;

	isDone_ = false;
}

template<typename T>
inline bool HitTracker<T>::isActive() const
{
	return isActive_;
}

template<typename T>
inline bool HitTracker<T>::isDone() const
{
	return isDone_;
}

template<typename T>
inline HitResult HitTracker<T>::hit(const T& toHit)
{
	if (!isActive())
		throw std::logic_error("tracker is not active");

	if (!slots_.contains(toHit))
		throw std::invalid_argument("element to hit not in set");

	Slot& slot = slots_.at(toHit);

	if (slot.next == slot.indices.size())
		return HitResult::ALREADY_STRUCK;

	struck_[slot.indices[slot.next++]] = true;
	++struckCount_;

	updateDone();

	return isDone_ ? HitResult::COMPLETED : HitResult::STRUCK;
}

template<typename T>
inline std::vector<T> HitTracker<T>::struck() const
{
	std::vector<T> vec;
	vec.reserve(struckCount_);

	for (size_t i = 0; i < elements_.size(); ++i)
	{
		if (struck_[i])
			vec.push_back(elements_[i]);
	}

	return vec;
}

template<typename T>
inline std::vector<T> HitTracker<T>::remaining() const
{
	std::vector<T> vec;
	vec.reserve(elements_.size() - struckCount_);

	for (size_t i = 0; i < elements_.size(); ++i)
	{
		if (!struck_[i])
			vec.push_back(elements_[i]);
	}

	return vec;
}

//////////////////////////////////////////////

template<typename T>
inline void HitTracker<T>::doAddElements(std::vector<T> toAdd)
{
	elements_.reserve(elements_.size() + toAdd.size());
	struck_.reserve(elements_.size() + toAdd.size());

	for (T& e : toAdd)
	{
		const size_t idx = elements_.size();

		slots_[e].indices.push_back(idx);

		struck_.push_back(false);

		elements_.push_back(std::move(e));
	}
}

template<typename T>
inline void HitTracker<T>::clearData()
{
	elements_.clear();

	struck_.clear();

	slots_.clear();

	struckCount_ = 0;
}

template<typename T>
inline void HitTracker<T>::updateDone()
{
	isDone_ = (struckCount_ == elements_.size());   // true when empty
}