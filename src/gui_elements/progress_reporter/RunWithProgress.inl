#pragma once
#include "RunWithProgress.hpp"
#include <thread>

template <typename T>
inline void RunWithProgress(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work,
    std::function<void(std::optional<T>)> onDone)
{
    std::thread(
        [reporter = std::move(reporter),
        work = std::move(work),
        onDone = std::move(onDone)]() mutable
        {
            DoRun<T>(
                std::move(reporter),
                std::move(work),
                std::move(onDone)
            );
        }
    ).detach();
}

template<typename T>
inline void DoRun(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work,
    std::function<void(std::optional<T>)> onDone)
{
    std::optional<T> workResult = DoWork(reporter, work);

    onDone(workResult);
}

template<typename T>
inline std::optional<T> DoWork(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work)
{
    std::optional<T> result;

    try
    {
        result = work(reporter);
    }
    catch (...)
    {
        result = std::nullopt;
    }

    return result;
}
