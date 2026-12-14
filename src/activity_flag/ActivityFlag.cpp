#include "ActivityFlag.hpp"
#include <utility>


ActivityFlag::Scope::Scope(std::atomic<bool>& f)
	: f_(&f)
{
}

ActivityFlag::Scope::~Scope()
{
    release();
}

ActivityFlag::Scope::Scope(Scope&& other) noexcept
    : f_(std::exchange(other.f_, nullptr))
{
}

ActivityFlag::Scope& ActivityFlag::Scope::operator=(Scope&& other) noexcept
{
    if (this != &other)
    {
        release();                                // free what we currently own

        f_ = std::exchange(other.f_, nullptr);    // take over the other's ownership
    }

    return *this;
}

void ActivityFlag::Scope::release() noexcept
{
    if (f_)
    {
        f_->store(false, std::memory_order_release);
        f_ = nullptr;
    }
}


/////////////////////////////////////////


std::optional<ActivityFlag::Scope> ActivityFlag::tryScope()
{
    bool expected = false;
    if (flag_.compare_exchange_strong(expected, true, std::memory_order_acquire))
        return Scope(flag_);

    return std::nullopt;
}

bool ActivityFlag::active() const
{
    return flag_.load(std::memory_order_acquire);
}
