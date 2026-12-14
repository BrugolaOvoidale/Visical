#pragma once
#include <vector>
#include <memory>
#include <logger/Log.hpp>
#include "MessageContext.hpp"
#include "../SourceId.hpp"


// Forward declarations
class IMessageTag;


/**
 * @brief Represents the body of a notification within the system.
 *
 * A MessageBody captures a specific occurrence, including its classification (Tag),
 * and associated metadata or execution logs.
 */
class MessageBody
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new MessageBody.
     * @param tag The tag defining the type or category of the body.
     * @param ctx Additional metadata context.
     * @param logs A collection of log entries associated with the event.
     */
    MessageBody(
        const IMessageTag& tag,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );

    /** @brief Returns a deep copy of the MessageBody and its metadata. */
    virtual std::shared_ptr<MessageBody> clone() const;

    virtual ~MessageBody() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the identifying tag of the body. */
    const IMessageTag& tag() const;

    /** @brief Returns the metadata context associated with this body. */
    const MessageContext& context() const;

    /** @brief Returns the list of log entries attached to this body. */
    const std::vector<Log>& getLogs() const;

private:
    // Non-owning pointer to the body tag.
    const IMessageTag* tag_;

    // Metadata storage.
    MessageContext context_;

    // Collection of related log entries.
    std::vector<Log> logs_;
};


////////////////////////////////////////////////////////////////////////


/**
 * @brief Represents a single, immutable notification within the system.
 *
 * A Message captures a specific occurrence, including origin (SourceId),
 * and associated metadata in the form of a MessageBody object.
 * The timestamp is automatically captured at the moment of construction.
 */
class IMessage
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message.
     * @param id The identifier of the component that generated this body.
     */
    IMessage(SourceId id);

    /** @brief Returns a deep copy of the Message and its metadata. */
    virtual std::shared_ptr<IMessage> clone() const = 0;

    /** @brief Returns a deep copy of the Message and its metadata. See specialized class for details. */
    virtual std::shared_ptr<IMessage> cheapClone() const = 0;

    virtual ~IMessage() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the message body. */
    virtual const MessageBody& getBody() const = 0;

    /** @brief Returns the Id of the source that produced this message. */
    SourceId sourceId() const;

    /** @brief Returns the system time when the message was created. */
    std::chrono::system_clock::time_point timestamp() const;

private:
    // Originator of the message.
    SourceId sourceId_;

    // Creation timestamp.
    std::chrono::system_clock::time_point timestamp_;
};


////////////////////////////////////////////////////////////////////////


/**
 * @brief Represents a single, immutable notification within the system.
 *
 * A Message captures a specific occurrence, including origin (SourceId),
 * and associated metadata in the form of a MessageBody object.
 * The timestamp is automatically captured at the moment of construction.
 */
class Message : public IMessage
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message.
     * @param id The identifier of the component that generated this body.
     */
    Message(
        MessageBody body,
        SourceId id
    );

    /** @brief Returns a deep copy of the Message and its metadata. */
    std::shared_ptr<IMessage> clone() const override;

    /** @brief Returns a deep copy of the Message and its metadata. Could not be cheaper. */
    std::shared_ptr<IMessage> cheapClone() const override { return clone(); }

    ~Message() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the message body. */
    const MessageBody& body() const;

    /** @brief Returns the message body. */
    const MessageBody& getBody() const override;

private:
    // Body of the message.
    MessageBody body_;
};
