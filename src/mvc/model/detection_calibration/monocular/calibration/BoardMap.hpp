#pragma once
#include <memory>
#include <object_registry/ObjectRegistry.hpp>


// Forward declarations
class Board;


/**
 * @brief Specialization of ObjectRegistry for Board objects.
 *
 * Maps Board objects using its internal registry index.
 */
using BoardMap = ObjectRegistry<std::shared_ptr<Board>>;


namespace std
{
    /**
     * @brief Template specialization for std::hash to allow ObjectRegistry::Id in unordered containers.
     */
    template <>
    struct hash<ObjectRegistry<std::shared_ptr<Board>>::Id>
    {
        std::size_t operator()(const ObjectRegistry<std::shared_ptr<Board>>::Id& id) const noexcept
        {
            return std::hash<std::uint32_t>{}(id.get());
        }
    };
}