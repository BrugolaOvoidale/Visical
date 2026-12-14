#include "RemovalCascadeTracker.hpp"
#include <hit_tracker/HitTracker.hpp>


RemovalCascadeTracker::RemovalCascadeTracker(const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger),
    tracker_(std::make_unique<HitTracker<std::string>>())
{
}

RemovalCascadeTracker::~RemovalCascadeTracker() = default;

//////////////////////////////////////////////////////////////////////////////////////////

void RemovalCascadeTracker::begin(std::vector<std::string> expectedCameraIds)
{
    std::lock_guard lock(mutex_);

    tracker_->addElements(std::move(expectedCameraIds));

    if (!tracker_->isActive())
        tracker_->start();
}

bool RemovalCascadeTracker::shouldHandle(const std::string& cameraId)
{
    std::lock_guard lock(mutex_);

    bool proceed = false;

    try
    {
        proceed = !tracker_->isActive();

        if (!proceed)
        {
            proceed = tracker_->isDone();

            if (!proceed && tracker_->hit(cameraId) == HitResult::COMPLETED)
            {
                proceed = true;
                tracker_->clear();
            }
        }
    }
    catch (const std::exception& ex)
    {
        updateLogs(Log(ex.what(), Log::Level::ERR));
    }
    catch (...)
    {
        updateLogs(Log("Unknown exception occurred", Log::Level::ERR));
    }

    return proceed;
}
