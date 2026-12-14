#pragma once
#include "StrongId.hpp"


template <typename Tag, typename Rep>
inline StrongId<Tag, Rep>::StrongId(Rep id)
    : value_(id)
{
}

//////////////////////////

template <typename Tag, typename Rep>
inline bool StrongId<Tag, Rep>::operator==(const StrongId& other) const
{
    return value_ == other.value_;
}

template<typename Tag, typename Rep>
inline auto StrongId<Tag, Rep>::operator<=>(const StrongId& other) const
{
    return value_ <=> other.value_;
}

//////////////////////////

template <typename Tag, typename Rep>
inline const Rep& StrongId<Tag, Rep>::get() const
{
    return value_;
}