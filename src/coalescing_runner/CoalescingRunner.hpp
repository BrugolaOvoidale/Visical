#pragma once
#include <functional>
#include <activity_flag/ActivityFlag.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Runs "passes" of a long job; requests that arrive while it runs are
 * coalesced into one extra pass instead of starting a second job.
 */
class CoalescingRunner
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using Interrupted = std::function<bool()>;
    using Pass = std::function<TaskResult(const Interrupted&)>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CoalescingRunner() = default;

    ~CoalescingRunner();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Return if it is running. */
    bool isRunning() const;

    /** @brief Asks the running job to do one more pass (call only if isRunning()). */
    void requestAnotherPass();

    /** @brief A pass should poll 'interrupted' and stop early when it returns true. */
    TaskResult run(const Pass& pass);

private:
    ActivityFlag running_;

    std::atomic<bool> anotherPass_{ false };
};
