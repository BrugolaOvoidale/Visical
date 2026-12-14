#include "LiveDetectionBuffer.hpp"


LiveDetectionBuffer::LiveDetectionBuffer(
    const std::shared_ptr<IDetectionEvents>& events,
    std::chrono::seconds retention)
    : events_(events),
      buffer_(std::make_unique<Buffer<LiveEntry>>(
          std::make_shared<TimeWindowPolicy<LiveEntry>>(
              retention,
              [](const LiveEntry& e) { return e.detection->timestamp(); })))
{
}

LiveDetectionBuffer::~LiveDetectionBuffer() = default;

///////////////////////////////////////////

void LiveDetectionBuffer::push(
    const std::shared_ptr<DetectionResult>& result,
    const std::shared_ptr<const CvImage>& image)
{
    {
        std::lock_guard lock(mutex_);
        buffer_->push(LiveEntry{ result, image });
    }

    events_->liveBoardStored(result);
}

std::optional<LiveEntry> LiveDetectionBuffer::find(DetectionResult::Id id) const
{
    std::lock_guard lock(mutex_);

    if (auto it = pinned_.find(id); it != pinned_.end())
        return it->second;

    for (const LiveEntry& entry : buffer_->items())
    {
        if (entry.detection->id() == id)
            return entry;
    }

    return std::nullopt;
}

std::shared_ptr<DetectionResult> LiveDetectionBuffer::latest() const
{
    std::lock_guard lock(mutex_);

    const std::optional<LiveEntry> entry = buffer_->back();
    return entry.has_value() ? entry->detection : nullptr;
}

bool LiveDetectionBuffer::pin(DetectionResult::Id id)
{
    std::lock_guard lock(mutex_);

    if (pinned_.contains(id))
        return true;

    for (const LiveEntry& entry : buffer_->items())
    {
        if (entry.detection->id() == id)
        {
            pinned_.insert_or_assign(id, entry);
            return true;
        }
    }

    return false;
}

void LiveDetectionBuffer::unpin(DetectionResult::Id id)
{
    std::lock_guard lock(mutex_);
    pinned_.erase(id);
}

void LiveDetectionBuffer::clearBuffer()
{
    std::lock_guard lock(mutex_);
    buffer_->clear();
}

void LiveDetectionBuffer::clearAll()
{
    std::lock_guard lock(mutex_);
    buffer_->clear();
    pinned_.clear();
}
