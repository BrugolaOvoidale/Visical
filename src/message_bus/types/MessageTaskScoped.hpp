#pragma once
#include "MessageTask.hpp"


// Forward declarations
class MessageDispatcher;


/**
 * @brief A RAII wrapper for task reporting.
 *
 * This class automatically manages the lifecycle of a MessageTask.
 * - Upon construction, it sends a **PENDING** message.
 * - Calling start() sends a **STARTED** message.
 * - Calling complete() sends a **SUCCESS** message.
 * - **Crucially**: If the object is destroyed before complete() is called,
 * it automatically sends a **FAIL** message in the destructor.
 */
class MessageTaskScoped
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor. Immediately broadcasts a PENDING message via the bus.
     */
    MessageTaskScoped(
        const IMessageTag& messageTag,
        const std::shared_ptr<MessageDispatcher>& messageBus,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );

    /** @brief Move constructor. Transfers ownership of the scoped task. */
    MessageTaskScoped(MessageTaskScoped&& other) noexcept;

    /**
     * @brief Destructor.
     * If the task hasn't been finalized (completed/aborted), it sends a FAIL message.
     */
    ~MessageTaskScoped();

    // Non-copyable to prevent duplicate "Finish" messages.
    MessageTaskScoped(const MessageTaskScoped&) = delete;


    //-----------------------------------------------------------------------------
    // Logical operators
    //-----------------------------------------------------------------------------

    // Move assignment.
    MessageTaskScoped& operator=(MessageTaskScoped&& other) noexcept;

    // Non-copyable to prevent duplicate "Finish" messages.
    MessageTaskScoped& operator=(const MessageTaskScoped&) = delete;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Transition the task to STARTED state. */
    void start(std::vector<Log> logs = {});

    /** @overload */
    void start(Log logs);


    /** @brief Transition the task to SUCCESS state and finalize. */
    void complete(std::vector<Log> logs = {});

    /** @overload */
    void complete(Log logs);


    /** @brief Transition the task to FAIL state and finalize. */
    void abort(std::vector<Log> logs);

    /** @overload */
    void abort(Log logs);

    /**
     * @brief Utility to abort if a condition is met.
     * @param condition If true, abort() is called.
     * @param logs Logs to attach if aborted.
     * @return The value of the condition.
     */
    [[nodiscard]] bool abortIf(bool condition, std::vector<Log> logs);

    /** @overload */
    [[nodiscard]] bool abortIf(bool condition, Log logs);

private:
    std::shared_ptr<MessageDispatcher> messageBus_;

    const IMessageTag* messageTag_;

    MessageTaskBody::TaskStatus status_;

    MessageContext ctx_;

    // Prevents the destructor from sending redundant FAIL messages.
    bool finalized_{ false };
};
