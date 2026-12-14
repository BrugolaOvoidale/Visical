#pragma once
#include "Message.hpp"


/**
 * @brief A message representing the state and logs of a simple
 * one shot event that carries a payload.
 */
template<typename T>
class MessageBodyP : public MessageBody
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message, carrying a payload.
     * @param tag The tag defining the type or category of the message.
     * @param T The payload carried by the message.
     * @param ctx Additional metadata context.
     * @param logs A collection of log entries associated with the event.
     */
    MessageBodyP(
        const IMessageTag& tag,
        T p,
        MessageContext ctx = {},
        std::vector<Log> logs = {}
    );

    std::shared_ptr<MessageBody> clone() const override;

    ~MessageBodyP() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Set the payload. */
    void setPayload(T p);

    /** @brief Return the payload. */
    const T& getPayload() const;

private:
    T payload_;
};


////////////////////////////////////////////////////////////////////////


/**
 * @brief A message representing the state and logs of a simple
 * one shot event that carries a payload.
 */
template<typename T>
class MessageP : public IMessage
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a new Message.
     * @param id The identifier of the component that generated this body.
     */
    MessageP(
        MessageBodyP<T> body,
        SourceId id
    );

    /** @brief Returns a deep copy of the Message and its metadata. */
    std::shared_ptr<IMessage> clone() const override;

    /** @brief Returns a deep copy of the Message and its metadata, without the payload. */
    std::shared_ptr<IMessage> cheapClone() const override;

    virtual ~MessageP() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the message body. */
    const MessageBodyP<T>& body() const;

    /** @brief Returns the message body. */
    const MessageBody& getBody() const override;

private:
    // Body of the message.
    MessageBodyP<T> body_;
};

#include "MessageP.inl"