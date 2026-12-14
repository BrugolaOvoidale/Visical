#pragma once
#include "MessageTask.hpp"


/**
 * @brief A message representing the state and logs of a discrete task
 * that produce a valid payload when it completes successfully.
 *
 * This class inherits from MessageTask and adds a templatable
 * payload, wrapped in a 'std::optional', that has value ONLY if
 * TaskStatus::SUCCESS.
 */
template<typename T>
class MessageTaskBodyP : public MessageTaskBody
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Detailed constructor for MessageTask.
     * 
     * Note that initial status is always PENDING when using public ctor,
     * as we can better handle the payload when is SUCCESS.
     * 
     * @param tag The message identifier tag.
     * @param ctx Execution context/metadata.
     * @param logs Initial collection of log entries.
     */
    MessageTaskBodyP(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );

    std::shared_ptr<MessageBody> clone() const override;

    ~MessageTaskBodyP() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /** @brief Creates a REJECTED status message. */
    static MessageTaskBodyP rejected(
        const IMessageTag& tag,
        std::vector<Log> logs,
        MessageContext ctx = {}
    );
    static MessageTaskBodyP rejected(
        const IMessageTag& tag,
        Log logs,
        MessageContext ctx
    );


    /** @brief Creates a PENDING status message. */
    static MessageTaskBodyP pending(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBodyP pending(
        const IMessageTag& tag,
        MessageContext ctx,
        Log logs
    );


    /** @brief Creates a STARTED status message. */
    static MessageTaskBodyP started(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBodyP started(
        const IMessageTag& tag,
        MessageContext ctx,
        Log logs
    );


    /** @brief Creates a SUCCESS status message. Valid payload is an hard requirement */
    static MessageTaskBodyP success(
        const IMessageTag& tag,
        T payload,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );
    static MessageTaskBodyP success(
        const IMessageTag& tag,
        T payload,
        MessageContext ctx,
        Log logs
    );


    /** @brief Creates a FAIL status message. */
    static MessageTaskBodyP fail(
        const IMessageTag& tag,
        std::vector<Log> logs,
        MessageContext ctx = {}
    );
    static MessageTaskBodyP fail(
        const IMessageTag& tag,
        Log logs,
        MessageContext ctx
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Safe payload access. Has value only if SUCCESS.
     */
    const std::optional<T>& tryGetPayload() const;

    /**
     * @brief Unsafe payload access, will call 'std::optional::value()' without checking. Has value only if SUCCESS.
     */
    const T& getPayload() const;

protected:
    // Protected constructor for factories methods to specify the TaskStatus.
    MessageTaskBodyP(
        const IMessageTag& tag,
        MessageContext ctx,
        MessageTaskBody::TaskStatus s,
        std::optional<T> p,
        std::vector<Log> logs
    );

private:
    std::optional<T> payload_;
};


////////////////////////////////////////////////////////////////////


/**
 * @brief A message representing the state and logs of a simple
 * one shot event that carries a payload.
 */
template<typename T>
class MessageTaskP : public IMessage
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message.
     * @param id The identifier of the component that generated this body.
     */
    MessageTaskP(
        MessageTaskBodyP<T> body,
        SourceId id
    );

    /** @brief Returns a deep copy of the Message and its metadata. */
    std::shared_ptr<IMessage> clone() const override;

    /** @brief Returns a cheaper copy of the Message and its metadata, without the payload. */
    std::shared_ptr<IMessage> cheapClone() const override;

    virtual ~MessageTaskP() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the message body. */
    const MessageBody& getBody() const override;

    /** @brief Returns the message body. */
    const MessageTaskBodyP<T>& body() const;

private:
    // Body of the message.
    MessageTaskBodyP<T> body_;
};


#include "MessageTaskP.inl"
