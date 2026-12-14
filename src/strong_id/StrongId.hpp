#pragma once
#include <compare>
#include <cstdint>
#include <functional>


struct NoTag{};

/**
 * @brief Unique identifier.
 */
template <typename Tag = NoTag, typename Rep = int>
class StrongId
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using rep_type = Rep;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /** @brief Constructs a StrongId from a specific value. */
    explicit StrongId(Rep id);

    ~StrongId() = default;


    //-----------------------------------------------------------------------------
    // Logical operators
    //-----------------------------------------------------------------------------

    bool operator==(const StrongId& other) const;
    auto operator<=>(const StrongId& other) const;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the underlying primitive value. */
    const Rep& get() const;

private:
    Rep value_;
};


namespace std
{
    /**
     * @brief Template specialization for std::hash to allow StrongId in unordered containers.
     */
    template <typename Tag, typename Rep>
    struct hash<StrongId<Tag, Rep>>
    {
        size_t operator()(const StrongId<Tag, Rep>& id) const noexcept
        {
            return std::hash<Rep>{}(id.get());
        }
    };
}

#include "StrongId.inl"
