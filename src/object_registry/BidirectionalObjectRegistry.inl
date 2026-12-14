#pragma once
#include "BidirectionalObjectRegistry.hpp"
#include <stdexcept>
#include <mutex>


template<typename T, typename ExternalId>
inline void BidirectionalObjectRegistry<T, ExternalId>::clear()
{
	std::unique_lock lock(mutex_);

	idToObject_.clear();
	extIdToId_.clear();
	idToExtId_.clear();
}

template<typename T, typename ExternalId>
inline BidirectionalObjectRegistry<T, ExternalId>::Id BidirectionalObjectRegistry<T, ExternalId>::insert(
	T obj,
	const ExternalId& extId)
{
	std::unique_lock lock(mutex_);

	BidirectionalObjectRegistry<T, ExternalId>::Id assignedId(++idCounter_);

	idToObject_.emplace(assignedId, std::move(obj));

	extIdToId_.emplace(extId, assignedId);

	idToExtId_.emplace(assignedId, extId);

	return assignedId;
}

template<typename T, typename ExternalId>
inline std::optional<typename BidirectionalObjectRegistry<T, ExternalId>::Id> BidirectionalObjectRegistry<T, ExternalId>::next(Id previous) const
{
	std::shared_lock lock(mutex_);

	auto it = idToObject_.find(previous);
	if (it == idToObject_.end())
		return std::nullopt;

	std::optional<BidirectionalObjectRegistry<T, ExternalId>::Id> nextId = std::nullopt;

	// Erase from the main map
	auto nextIt = std::next(it);

	// Determine what to return
	if (nextIt != idToObject_.end())
	{
		// There is a next element
		nextId = nextIt->first;
	}
	else if (!idToObject_.empty())
	{
		// No next element, but not empty -> return previous element
		nextId = std::prev(idToObject_.end())->first;
	}
	else
	{
		// Collection is now empty
		nextId = BidirectionalObjectRegistry<T, ExternalId>::Id(0);
	}

	return nextId;
}

template<typename T, typename ExternalId>
inline std::optional<typename BidirectionalObjectRegistry<T, ExternalId>::Id> BidirectionalObjectRegistry<T, ExternalId>::remove(BidirectionalObjectRegistry<T, ExternalId>::Id toRemoveId)
{
	std::unique_lock lock(mutex_);

	auto it = idToObject_.find(toRemoveId);
	if (it == idToObject_.end())
		return std::nullopt;

	std::optional<BidirectionalObjectRegistry<T, ExternalId>::Id> nextId = std::nullopt;

	// Erase from the auxiliary containers first
	ExternalId extId = idToExtId_.at(toRemoveId);

	extIdToId_.erase(extId);

	idToExtId_.erase(toRemoveId);

	// Erase from the main map
	auto nextIt = idToObject_.erase(it);

	// Determine what to return
	if (nextIt != idToObject_.end())
	{
		// There is a next element
		nextId = nextIt->first;
	}
	else if (!idToObject_.empty())
	{
		// No next element, but not empty -> return previous element
		nextId = std::prev(idToObject_.end())->first;
	}
	else
	{
		// Collection is now empty
		nextId = BidirectionalObjectRegistry<T, ExternalId>::Id(0);
	}

	return nextId;
}

template<typename T, typename ExternalId>
inline std::optional<typename BidirectionalObjectRegistry<T, ExternalId>::Id> BidirectionalObjectRegistry<T, ExternalId>::remove(const ExternalId& toRemoveId)
{
	std::unique_lock lock(mutex_);

	auto it = extIdToId_.find(toRemoveId);
	if (it == extIdToId_.end())
		return std::nullopt;

	return remove(it->second);
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::replace(
	BidirectionalObjectRegistry<T, ExternalId>::Id toUpdateId,
	T obj,
	const ExternalId& newExtId)
{
	std::unique_lock lock(mutex_);

	auto it = idToObject_.find(toUpdateId);
	if (it == idToObject_.end())
		return false;

	// Get old ExternalId
	const ExternalId& oldExtId = idToExtId_.at(toUpdateId);

	// Optional: prevent collisions
	auto existing = extIdToId_.find(newExtId);
	if (existing != extIdToId_.end() && existing->second != toUpdateId)
		return false;

	// Remove old mapping
	extIdToId_.erase(oldExtId);

	// Replace object
	it->second = std::move(obj);

	// Insert new mapping
	extIdToId_.emplace(newExtId, toUpdateId);
	idToExtId_.emplace(toUpdateId, newExtId);

	return true;
}

template<typename T, typename ExternalId>
inline const std::map<typename BidirectionalObjectRegistry<T, ExternalId>::Id, T>& BidirectionalObjectRegistry<T, ExternalId>::getAll() const
{
	std::shared_lock lock(mutex_);

	return idToObject_;
}

template<typename T, typename ExternalId>
inline std::optional<typename BidirectionalObjectRegistry<T, ExternalId>::Id> BidirectionalObjectRegistry<T, ExternalId>::findId(const ExternalId& extId) const
{
	std::shared_lock lock(mutex_);

	auto it = extIdToId_.find(extId);
	if (it == extIdToId_.end())
		return std::nullopt;

	return it->second;
}

template<typename T, typename ExternalId>
inline std::optional<ExternalId> BidirectionalObjectRegistry<T, ExternalId>::findId(const Id& slot) const
{
	std::shared_lock lock(mutex_);

	auto it = idToExtId_.find(slot);
	if (it == idToExtId_.end())
		return std::nullopt;

	return it->second;
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::contains(Id slot) const
{
	std::shared_lock lock(mutex_);

	auto it = idToObject_.find(slot);
	if (it == idToObject_.end())
		return false;

	return true;
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::contains(const ExternalId& extId) const
{
	std::shared_lock lock(mutex_);

	return findId(extId).has_value();
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::at(BidirectionalObjectRegistry<T, ExternalId>::Id slot) const
{
	std::shared_lock lock(mutex_);

	auto it = idToObject_.find(slot);
	if (it == idToObject_.end())
		throw std::out_of_range("BidirectionalObjectRegistry::at: slot not found");

	return it->second;
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::at(const ExternalId& nextId) const
{
	std::shared_lock lock(mutex_);

	auto it = extIdToId_.find(nextId);
	if (it == extIdToId_.end())
		throw std::out_of_range("BidirectionalObjectRegistry::at: slot not found");

	return at(it->second);
}

template<typename T, typename ExternalId>
inline std::optional<T> BidirectionalObjectRegistry<T, ExternalId>::find(BidirectionalObjectRegistry<T, ExternalId>::Id slot) const
{
	try { return at(slot); } catch (...) {}

	return std::nullopt;
}

template<typename T, typename ExternalId>
inline std::optional<T> BidirectionalObjectRegistry<T, ExternalId>::find(const ExternalId& extId) const
{
	try { return at(extId); }
	catch (...) {}

	return std::nullopt;
}

template<typename T, typename ExternalId>
inline size_t BidirectionalObjectRegistry<T, ExternalId>::size() const
{
	std::shared_lock lock(mutex_);

	return idToObject_.size();
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::empty() const
{
	std::shared_lock lock(mutex_);

	return idToObject_.empty();
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::front() const
{
	std::shared_lock lock(mutex_);

	if (idToObject_.empty())
		throw std::out_of_range("BidirectionalObjectRegistry::front: slot not found");

	return idToObject_.begin()->second;
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::back() const
{
	std::shared_lock lock(mutex_);

	if (idToObject_.empty())
		throw std::out_of_range("BidirectionalObjectRegistry::back: slot not found");

	return std::prev(idToObject_.end())->second;
}


/////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////


template<typename T, typename ExternalId>
inline BidirectionalObjectRegistry<T, ExternalId>::Info::Info(const std::shared_ptr<BidirectionalObjectRegistry<T, ExternalId>>& registry)
{
	if (!registry)
		throw std::invalid_argument("registry is nullptr");

	registry_ = registry;
}

/////////////////////////////////////////////////////////////////

template<typename T, typename ExternalId>
inline const std::map<typename BidirectionalObjectRegistry<T, ExternalId>::Id, T>& BidirectionalObjectRegistry<T, ExternalId>::Info::getAll() const
{
	return registry_->getAll();
}

template<typename T, typename ExternalId>
inline std::optional<typename BidirectionalObjectRegistry<T, ExternalId>::Id> BidirectionalObjectRegistry<T, ExternalId>::Info::findId(const ExternalId& extId) const
{
	return registry_->findId(extId);
}

template<typename T, typename ExternalId>
inline std::optional<ExternalId> BidirectionalObjectRegistry<T, ExternalId>::Info::findId(const BidirectionalObjectRegistry<T, ExternalId>::Id& extId) const
{
	return registry_->findId(extId);
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::Info::contains(Id slot) const
{
	return registry_->contains(slot);
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::Info::contains(const ExternalId& extId) const
{
	return registry_->contains(extId);
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::Info::at(BidirectionalObjectRegistry<T, ExternalId>::Id slot) const
{
	return registry_->at(slot);
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::Info::at(const ExternalId& extId) const
{
	return registry_->at(extId);
}

template<typename T, typename ExternalId>
inline std::optional<T> BidirectionalObjectRegistry<T, ExternalId>::Info::find(BidirectionalObjectRegistry<T, ExternalId>::Id slot) const
{
	return registry_->find(slot);
}

template<typename T, typename ExternalId>
inline std::optional<T> BidirectionalObjectRegistry<T, ExternalId>::Info::find(const ExternalId& extId) const
{
	return registry_->find(extId);
}

template<typename T, typename ExternalId>
inline size_t BidirectionalObjectRegistry<T, ExternalId>::Info::size() const
{
	return registry_->size();
}

template<typename T, typename ExternalId>
inline bool BidirectionalObjectRegistry<T, ExternalId>::Info::empty() const
{
	return registry_->empty();
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::Info::front() const
{
	return registry_->front();
}

template<typename T, typename ExternalId>
inline const T& BidirectionalObjectRegistry<T, ExternalId>::Info::back() const
{
	return registry_->back();
}