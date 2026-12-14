#include "LogSink.hpp"
#include "Logger.hpp"


LogSink::LogSink(const std::shared_ptr<Logger>& logger)
    : logger_(logger)
{
}

LogSink::~LogSink() = default;

/////////////////////////////////////////////////////////////////////////

void LogSink::attachLogger(const std::shared_ptr<Logger>& logger)
{
	if (!logger) return;

    logger_ = logger;
}

void LogSink::detachLogger()
{
    logger_.reset();
}

const std::shared_ptr<Logger>& LogSink::getLogger() const
{
    return logger_;
}

/////////////////////////////////////////////////////////////////////////

void LogSink::updateLogs(std::vector<Log> logs) const
{
    if (!logger_)
        return;

    if (logs.empty())
        return;

    logger_->appendLogs(std::move(logs));
}

void LogSink::updateLogs(Log logs) const
{
    updateLogs(std::vector<Log>{ std::move(logs) });
}
