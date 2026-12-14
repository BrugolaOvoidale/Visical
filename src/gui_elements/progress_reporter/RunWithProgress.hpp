#pragma once
#include <optional>
#include <functional>
#include <wx/window.h>
#include "ProgressReporter.hpp"


/**
 * Runs a long task with a progress dialog.
 *
 * @param maximum    Maximum progress value (0 = indeterminate / pulse only)
 * @param work       Callable that receives a ProgressReporter& and returns T
 *                   The work function should periodically call reporter.Report(...)
 *                   and check reporter.IsCancelled().
 *
 * Returns std::nullopt if the user cancelled, otherwise the result of work.
 */
template <typename T>
void RunWithProgress(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work,
    std::function<void(std::optional<T>)> onDone
);

template <typename T>
void DoRun(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work,
    std::function<void(std::optional<T>)> onDone
);

template <typename T>
std::optional<T> DoWork(
    std::shared_ptr<ProgressReporter> reporter,
    std::function<T(const std::shared_ptr<ProgressReporter>&)> work
);

#include "RunWithProgress.inl"
