#include "CoalescingRunner.hpp"


CoalescingRunner::~CoalescingRunner() = default;

////////////////////////////////////////////////

bool CoalescingRunner::isRunning() const
{
    return running_.active();
}

void CoalescingRunner::requestAnotherPass()
{
    anotherPass_.store(true);
}

TaskResult CoalescingRunner::run(const Pass& pass)
{
    std::optional<ActivityFlag::Scope> scope = running_.tryScope();
    const Interrupted interrupted = [this] { return anotherPass_.load(); };

    while (true)
    {
        TaskResult result = pass(interrupted);
        if (!result.isSuccess())
            return result;

        if (!anotherPass_.exchange(false))
            return true;
    }
}
