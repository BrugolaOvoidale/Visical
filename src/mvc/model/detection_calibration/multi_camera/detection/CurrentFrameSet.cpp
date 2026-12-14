#include "CurrentFrameSet.hpp"
#include <frame_set/FrameSet.hpp>


CurrentFrameSet::CurrentFrameSet(std::shared_ptr<FrameSetMetadata> metadata)
	: metadata_(std::move(metadata))
{

}

CurrentFrameSet::~CurrentFrameSet() = default;

////////////////////////////////////////////////////////////////////////////

void CurrentFrameSet::set(std::shared_ptr<FrameSetMetadata> metadata)
{
    std::lock_guard lock(mutex_);
    metadata_ = std::move(metadata);
}

std::shared_ptr<FrameSetMetadata> CurrentFrameSet::get() const
{
    std::lock_guard lock(mutex_);
    return metadata_;
}

std::string CurrentFrameSet::describe() const
{
    const std::shared_ptr<FrameSetMetadata> metadata = get();

    return metadata ? std::to_string(metadata->id().get()) : std::string("<none>");
}
