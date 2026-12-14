#include "LiveFrameSetBuffer.hpp"
#include "DetectionFrameSetResult.hpp"


LiveFrameSetBuffer::LiveFrameSetBuffer(TaskPoster post,
    EvictedHandler onEvicted,
    std::chrono::seconds retention)
    : post_(std::move(post)),
      onEvicted_(std::move(onEvicted)),
      buffer_(std::make_unique<DispatcherBuffer<std::shared_ptr<EvaluatedFrameSet>>>(
          std::make_shared<TimeWindowPolicy<std::shared_ptr<EvaluatedFrameSet>>>(
              retention,
              [](const std::shared_ptr<EvaluatedFrameSet>& e) { return e->object()->timestamp(); })))
{
    buffer_->subscribe(MSG_EVICTED_ITEMS<std::shared_ptr<EvaluatedFrameSet>>, &LiveFrameSetBuffer::onEvictedMessage, this);
}

LiveFrameSetBuffer::~LiveFrameSetBuffer() = default;

///////////////////////////////////////////////////////

void LiveFrameSetBuffer::push(std::shared_ptr<EvaluatedFrameSet> frameSet)
{
    std::lock_guard lock(mutex_);
    buffer_->push(std::move(frameSet));
}

std::optional<std::shared_ptr<EvaluatedFrameSet>> LiveFrameSetBuffer::find(SyncedFrameSetMetadata::Id id) const
{
    std::vector<std::shared_ptr<EvaluatedFrameSet>> entries;
    {
        std::lock_guard lock(mutex_);
        entries = buffer_->items();
    }

    const auto it = std::find_if(
        entries.begin(), entries.end(),
        [&id](const std::shared_ptr<EvaluatedFrameSet>& e) { return e->object()->frameSetMetadata()->id() == id; }
    );

    if (it == entries.end())
        return std::nullopt;

    return *it;
}

std::optional<std::shared_ptr<EvaluatedFrameSet>> LiveFrameSetBuffer::latest() const
{
    std::lock_guard lock(mutex_);
    return buffer_->back();
}

void LiveFrameSetBuffer::clear()
{
    std::lock_guard lock(mutex_);
    buffer_->clear();
}

//
void LiveFrameSetBuffer::onEvictedMessage(const MessageP<std::vector<std::shared_ptr<EvaluatedFrameSet>>>& message)
{
    // Eviction is raised from whichever thread pushed: hand it over to the worker.
    const std::vector<std::shared_ptr<EvaluatedFrameSet>> evicted = message.body().getPayload();

    post_([this, evicted] { if (onEvicted_) onEvicted_(evicted); });
}
