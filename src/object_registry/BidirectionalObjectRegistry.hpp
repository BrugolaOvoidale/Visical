#pragma once
#include <cstdint>
#include <memory>
#include <shared_mutex>
#include <optional>
#include <map>
#include <strong_id/StrongId.hpp>


/**
 * @brief A registry that maps objects to both an internal Id and an ExternalId.
 * 
 * This class facilitates two-way lookups:
 * 
 * 1. Find an object or ExternalId using a Id.
 * 
 * 2. Find an object or Id using an ExternalId.
 * 
 * @tparam T The type of object to be stored.
 * @tparam ExternalId The type used as an external unique identifier.
 */
template<typename T, typename ExternalId>
class BidirectionalObjectRegistry
{
public:
    //-----------------------------------------------------------------------------
    // Support classes
    //-----------------------------------------------------------------------------

    struct IdTag {};

    /** * @brief Represents a stable internal index/slot for an object within the registry. */
    using Id = StrongId<IdTag, std::uint32_t>;


    class Info
    {
    public:
        //-----------------------------------------------------------------------------
        // Constructor/Destructor
        //-----------------------------------------------------------------------------

        Info(const std::shared_ptr<BidirectionalObjectRegistry<T, ExternalId>>& registry);

        ~Info() = default;


        //-----------------------------------------------------------------------------
        // Class operators
        //-----------------------------------------------------------------------------

        const std::map<Id, T>& getAll() const;

        std::optional<Id> findId(const ExternalId& extId) const;

        std::optional<ExternalId> findId(const Id& extId) const;

        bool contains(Id slot) const;

        bool contains(const ExternalId& extId) const;

        const T& at(Id Id) const;

        const T& at(const ExternalId& extId) const;

        std::optional<T> find(Id Id) const;

        std::optional<T> find(const ExternalId& extId) const;

        size_t size() const;

        bool empty() const;

        const T& front() const;

        const T& back() const;

        void clear();

    private:
        // Shared pointer of the registry.
        std::shared_ptr<BidirectionalObjectRegistry<T, ExternalId>> registry_;
    };

    /** @brief Represents a single entry in the registry. */
	using Entry = std::pair<Id, T>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    BidirectionalObjectRegistry() = default;

    ~BidirectionalObjectRegistry() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Inserts an object with a corresponding external identifier.
     * @param obj The object to store.
     * @param extId The unique external Id to associate with this object.
     * @return The generated Id assigned to this entry.
     */
    Id insert(T obj, const ExternalId& extId);

    /**
     * @brief Returns the next internal Id.
     * @param current The previous slot to next.
     * @return std::optional<Id>
     * - @b std::nullopt: If the Id was not found.
     * - @b >0: The Id of the next element, or the previous element if the removed one was the last.
     */
    std::optional<Id> next(Id previous) const;

    /**
     * @brief Removes an entry using its internal Id.
     * @param toRemoveId The slot to clear.
     * @return std::optional<Id>
     * - @b std::nullopt: If the Id was not found.
     * - @b 0: If the object was removed but the collection is now empty.
     * - @b >0: The Id of the next element, or the previous element if the removed one was the last.
     */
    std::optional<Id> remove(Id toRemoveId);

    /**
     * @brief Removes an entry using its ExternalId.
     * @param extId The external identifier to search for.
     * @return std::optional<Id>
     * - std::nullopt: If the Id was not found.
     * - 0: If the object was removed but the collection is now empty.
     * - >0: The Id of the next element, or the previous element if the removed one was the last.
     */
    std::optional<Id> remove(const ExternalId& extId);

    /**
     * @brief Updates both the object and its external identifier for a given slot.
     * @param toUpdateId The slot to modify.
     * @param obj The new object data.
     * @param newExtId The new external Id.
     * @return true if the slot existed and was updated.
     */
    bool replace(
        Id toUpdateId,
        T obj,
        const ExternalId& newExtId
    );

    /** @brief Returns a reference to the internal Id-to-Object map. */
    const std::map<Id, T>& getAll() const;

    std::optional<Id> findId(const ExternalId& extId) const;

    std::optional<ExternalId> findId(const Id& slot) const;

    /** @brief Checks if a specific Id exists. */
    bool contains(Id slot) const;

    /** @brief Checks if a specific ExternalId exists. */
    bool contains(const ExternalId& extId) const;

    /** @brief Accesses an object by its Id. @throw std::out_of_range if not found. */
    const T& at(Id Id) const;

    /** @brief Accesses an object by its ExternalId. @throw std::out_of_range if not found. */
    const T& at(const ExternalId& extId) const;

    /** @brief Accesses an object by its Id. @returns std::nullopt if not found. */
    std::optional<T> find(Id Id) const;

    /** @brief Accesses an object by its ExternalId. @returns std::nullopt if not found. */
    std::optional<T> find(const ExternalId& extId) const;

    /** @brief Returns current population size. */
    size_t size() const;

    /** @brief Returns true if registry is empty. */
    bool empty() const;

    /** @brief Accesses the first element (lowest Id value). */
    const T& front() const;

    /** @brief Accesses the last element (highest Id value). */
    const T& back() const;

    /** @brief Clears all objects and Id mappings. */
    void clear();

private:
    // Protects registry from concurrent accesses.
    mutable std::shared_mutex mutex_;

    ///< Primary storage: Id -> Data
    std::map<Id, T> idToObject_;

    ///< Secondary index: ExternalId -> Id
    std::unordered_map<ExternalId, Id> extIdToId_;

    ///< Reverse index: Id -> ExternalId
    std::unordered_map<Id, ExternalId> idToExtId_;

    std::uint32_t idCounter_{ 0 };
};

#include "BidirectionalObjectRegistry.inl"