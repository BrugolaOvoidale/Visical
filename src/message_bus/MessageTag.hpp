#pragma once
#include <string_view>
#include <cstdint>
#include <strong_id/StrongId.hpp>


/**
 * @brief Macro to define and initialize a global MessageTag.
 * @param T The data type associated with the message.
 * @param NAME The variable name and string identifier for the tag.
 */
#define REGISTER_MESSAGE(T, NAME) \
    inline const MessageTag<T> NAME{#NAME};


/**
 * @brief Base class for message tags, providing non-templated Id and Name access.
 */
class IMessageTag
{
public:
    struct IdTag{};

    /** * @brief Wrapper for the numeric message identifier to ensure type safety. */
    using Id = StrongId<IdTag, std::uint32_t>;

    /**
     * @brief Constructs a tag and assigns it a unique Id.
     * @param name The string representation of the message type.
     */
    explicit IMessageTag(std::string_view name);

    virtual ~IMessageTag() = default;

    /** @brief Gets the unique Id of this message tag. */
    Id id() const;

    /** @brief Gets the string name of this message tag. */
    std::string_view name() const;

private:
    const Id id_;

    const std::string_view name_;
};


/**
 * @brief Templated tag used to associate a message name with a specific payload type T.
 * @tparam T The payload type.
 */
template<typename T>
class MessageTag : public IMessageTag
{
public:
    explicit MessageTag(std::string_view name)
        : IMessageTag(name)
    {
    }

    ~MessageTag() = default;
};
