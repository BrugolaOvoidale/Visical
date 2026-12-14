#include "MessageTag.hpp"
#include <strong_id/IdAllocator.hpp>


static IdAllocator<std::uint32_t> gAllocator;


/////////////////////////////////////////////////////////////////


IMessageTag::IMessageTag(std::string_view name)
    : id_(gAllocator.allocate()),
    name_(name)
{
}

IMessageTag::Id IMessageTag::id() const
{
    return id_;
}

std::string_view IMessageTag::name() const
{
    return name_;
}