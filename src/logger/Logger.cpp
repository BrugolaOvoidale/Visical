#include "Logger.hpp"


Logger::Logger(size_t bufferSize)
    : bufferSize_(bufferSize),
    logs_(std::make_unique<std::deque<Log>>())
{

}

////////////////////////////////////////////////////////////

std::vector<size_t> Logger::appendLogs(std::vector<Log> logs) const
{
    const size_t bSize = bufferSize_.load();

    if (bSize == 0)
        return {};

    std::vector<size_t> poppedIndices;

    {
        std::unique_lock lock(logsMutex_);

        for (auto& l : logs)
        {
            if (logs_->size() == bSize)
            {
                poppedIndices.push_back(logs_->size() - 1);

                logs_->pop_back();
            }

            logs_->push_back(std::move(l));
        }
    }

    return poppedIndices;
}

std::vector<size_t> Logger::appendLogs(Log logs) const
{
    return appendLogs(std::vector<Log>{ std::move(logs) });
}

std::vector<Log> Logger::getLogs() const
{
    std::shared_lock lock(logsMutex_);

    return { logs_->begin(), logs_->end() };
}
