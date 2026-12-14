#pragma once
#include "Message.hpp"


/**
 * @brief A message representing the state and logs of a discrete task.
 * 
 * This class inherits from Message and adds state tracking (TaskStatus).
 * It is typically used to communicate the progress
 * or outcome of asynchronous operations across the system.
 */
class MessageTaskBody : public MessageBody
{
public:
    //-----------------------------------------------------------------------------
    // Enums
    //-----------------------------------------------------------------------------

    /** @brief Represents the lifecycle stages of a task. */
    enum class TaskStatus {
        REJECTED,   ///< Task was denied execution (e.g., invalid parameters).
        PENDING,    ///< Task entered the queue
        STARTED,    ///< Task execution is started.
        SUCCESS,    ///< Task completed successfully.
        FAIL        ///< Task failed during execution.
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Detailed constructor for MessageTask.
     * @param tag The message identifier tag.
     * @param ctx Execution context/metadata.
     * @param s Initial status.
     * @param logs Initial collection of log entries.
     */
    MessageTaskBody(
        const IMessageTag& tag,
        MessageContext ctx = {},
        TaskStatus s = TaskStatus::PENDING,
        std::vector<Log> logs = {}
    );

    std::shared_ptr<MessageBody> clone() const override;

	~MessageTaskBody() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /** @brief Creates a REJECTED status message. */
    static MessageTaskBody rejected(
        const IMessageTag& tag,
        std::vector<Log> logs,
        MessageContext ctx = {}
    );
    static MessageTaskBody rejected(
        const IMessageTag& tag,
        Log logs,
        MessageContext ctx
    );


    /** @brief Creates a PENDING status message. */
    static MessageTaskBody pending(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBody pending(
        const IMessageTag& tag,
        MessageContext ctx,
        Log logs
    );


    /** @brief Creates a STARTED status message. */
    static MessageTaskBody started(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBody started(
        const IMessageTag& tag,
        MessageContext ctx,
        Log logs
    );

    
    /** @brief Creates a SUCCESS status message. */
    static MessageTaskBody success(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBody success(
        const IMessageTag& tag,
        MessageContext ctx,
        Log logs
    );


    /** @brief Creates a FAIL status message. */
    static MessageTaskBody fail(
        const IMessageTag& tag,
        std::vector<Log> logs,
        MessageContext ctx = {}
    );
    static MessageTaskBody fail(
        const IMessageTag& tag,
        Log logs,
        MessageContext ctx
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the current status of the task. */
    TaskStatus status() const;

private:
    TaskStatus status_;
};


template <>
struct EnumTraits<MessageTaskBody::TaskStatus> {
    static constexpr std::array<std::pair<MessageTaskBody::TaskStatus, const char*>, 5> values{ {
    {MessageTaskBody::TaskStatus::PENDING, "PENDING"},
    {MessageTaskBody::TaskStatus::REJECTED, "REJECTED"},
    {MessageTaskBody::TaskStatus::STARTED, "STARTED"},
    {MessageTaskBody::TaskStatus::SUCCESS, "SUCCESS"},
    {MessageTaskBody::TaskStatus::FAIL, "FAIL"}
    } };
};


////////////////////////////////////////////////////////////////////


/**
 * @brief A message representing the state and logs of a discrete task.
 */
class MessageTask : public IMessage
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message.
     * @param id The identifier of the component that generated this body.
     */
    MessageTask(
        MessageTaskBody body,
        SourceId id
    );

    /** @brief Returns a deep copy of the Message and its metadata. */
    std::shared_ptr<IMessage> clone() const override;

    /** @brief Returns a deep copy of the Message and its metadata. Could not be cheaper. */
    std::shared_ptr<IMessage> cheapClone() const override { return clone(); }

    virtual ~MessageTask() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the message body. */
    const MessageTaskBody& body() const;

    /** @brief Returns the message body. */
    const MessageBody& getBody() const override;

private:
    // Body of the message.
    MessageTaskBody body_;
};
