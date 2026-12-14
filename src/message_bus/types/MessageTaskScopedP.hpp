#pragma once
#include "MessageTaskP.hpp"
#include "../MessageDispatcher.hpp"


/**
 * @brief A RAII wrapper for task reporting.
 *
 * This class automatically manages the lifecycle of a MessageTask.
 * - Upon construction, it sends a **PENDING** message.
 * - Calling start() sends a **STARTED** message.
 * - Calling complete() sends a **SUCCESS** message paired with the payload.
 * - **Crucially**: If the object is destroyed before complete() is called,
 * it automatically sends a **FAIL** message in the destructor.
 */
template<typename T>
class MessageTaskScopedP
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor. Immediately broadcasts a PENDING message via the bus.
     */
    MessageTaskScopedP(
        const IMessageTag& messageTag,
        const std::shared_ptr<MessageDispatcher>& messageBus,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );

    /** @brief Move constructor. Transfers ownership of the scoped task. */
    MessageTaskScopedP(MessageTaskScopedP&& other) noexcept;

    /**
     * @brief Destructor.
     * If the task hasn't been finalized (completed/aborted), it sends a FAIL message.
     */
    ~MessageTaskScopedP();

    // Non-copyable to prevent duplicate "Finish" messages.
    MessageTaskScopedP(const MessageTaskScopedP&) = delete;


    //-----------------------------------------------------------------------------
    // Logical operators
    //-----------------------------------------------------------------------------

    // Move assignment.
    MessageTaskScopedP& operator=(MessageTaskScopedP&& other) noexcept;

    // Non-copyable to prevent duplicate "Finish" messages.
    MessageTaskScopedP& operator=(const MessageTaskScopedP&) = delete;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Transition the task to STARTED state. */
    void start(std::vector<Log> logs = {});

    /** @overload */
    void start(Log logs);


    /** @brief Transition the task to SUCCESS state and finalize. */
    void complete(T payload, std::vector<Log> logs = {});

    /** @overload */
    void complete(T payload, Log logs);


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
    bool finalized_ = false;
};


#include "MessageTaskScopedP.inl"


template<typename T>
MessageTaskScopedP(
    const MessageTag<MessageTaskP<T>>&,
    const std::shared_ptr<MessageDispatcher>&,
    MessageContext,
    std::vector<Log> = {})
    -> MessageTaskScopedP<T>;

//template<typename T>
//MessageTaskScopedP(
//    const IMessageTag&,
//    const std::shared_ptr<MessageDispatcher>&,
//    SourceId,
//    MessageContext,
//    std::vector<Log> = {})
//    -> MessageTaskScopedP<T>;