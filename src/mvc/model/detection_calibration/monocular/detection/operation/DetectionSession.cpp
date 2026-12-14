#include "DetectionSession.hpp"


DetectionSession::~DetectionSession() = default;

////////////////////////////////////////////////

TaskEnqueueResult DetectionSession::tryAcquireStart()
{
    if (isOn())
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Session is already on", Log::Level::INFO } };
    }

    if (startRequested_.exchange(true))
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to start a session", Log::Level::INFO } };
    }

    return TaskEnqueueResult::Status::NO_ERRORS;
}

bool DetectionSession::requiresReset(
    Type newType,
    const std::string& cameraId) const
{
    const Type previous = type_.load();
    if (previous == Type::NONE)
        return false;

    if (previous != newType)
        return true;

    const std::shared_ptr<const DetectionSessionConfig> cfg = config();
    return cfg && cfg->cameraId != cameraId;
}

void DetectionSession::activate(
    Type type,
    std::shared_ptr<const DetectionSessionConfig> config)
{
    {
        std::lock_guard lock(configMutex_);
        config_ = std::move(config);
    }

    type_.store(type);
}

void DetectionSession::markStarted()
{
    startRequested_.store(false);
}

void DetectionSession::abortStart()
{
    startRequested_.store(false);
    stopRequested_.store(false);
}

void DetectionSession::reset()
{
    {
        std::lock_guard lock(configMutex_);
        config_.reset();
    }

    type_.store(Type::NONE);

    live_.store(false);
}

TaskEnqueueResult DetectionSession::requestStop()
{
    if (!isOn())
    {
        return { TaskEnqueueResult::Status::ALREADY_DONE, { "Session is not running", Log::Level::INFO } };
    }

    // "If it was already true, bail out. Otherwise, I now own the stop."
    if (stopRequested_.exchange(true))
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to stopping session", Log::Level::INFO } };
    }

    return TaskEnqueueResult::Status::NO_ERRORS;
}

bool DetectionSession::stopRequested() const
{
    return stopRequested_.load();
}

bool DetectionSession::consumeStopRequest()
{
    return stopRequested_.exchange(false);
}

void DetectionSession::clearStopRequest()
{
    stopRequested_.store(false);
}

std::optional<ActivityFlag::Scope> DetectionSession::beginActivity()
{
    return activity_.tryScope();
}

bool DetectionSession::isOn() const
{
    return activity_.active();
}

bool DetectionSession::isStarting() const
{
    return startRequested_.load();
}

DetectionSession::Type DetectionSession::type() const
{
    return type_.load();
}

bool DetectionSession::isLive() const
{
    return live_.load();
}

void DetectionSession::setLive(bool live)
{
    live_.store(live);
}

std::shared_ptr<const DetectionSessionConfig> DetectionSession::config() const
{
    std::lock_guard lock(configMutex_);
    return config_;
}

std::optional<std::string> DetectionSession::cameraId() const
{
    const std::shared_ptr<const DetectionSessionConfig> cfg = config();
    if (!cfg)
        return std::nullopt;

    return cfg->cameraId;
}

void DetectionSession::updateIntrinsics(const CameraIntrinsics& intrinsics)
{
    std::lock_guard lock(configMutex_);
    if (!config_)
        return;

    std::shared_ptr<DetectionSessionConfig> next = std::make_shared<DetectionSessionConfig>(*config_);
    next->intrinsics = intrinsics;

    config_ = std::move(next);
}

void DetectionSession::updatePattern(std::shared_ptr<const PatternParameters> pattern)
{
    std::lock_guard lock(configMutex_);
    if (!config_)
        return;

    std::shared_ptr<DetectionSessionConfig> next = std::make_shared<DetectionSessionConfig>(*config_);
    next->pattern = std::move(pattern);

    config_ = std::move(next);
}
