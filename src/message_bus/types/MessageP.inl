#pragma once
#include "MessageP.hpp"


template<typename T>
MessageBodyP<T>::MessageBodyP(
    const IMessageTag& tag,
    T p,
    MessageContext ctx,
    std::vector<Log> logs)
    : MessageBody(tag, std::move(ctx), std::move(logs)),
    payload_(std::move(p))
{
}

template<typename T>
inline std::shared_ptr<MessageBody> MessageBodyP<T>::clone() const
{
    return std::make_shared<MessageBodyP<T>>(*this);
}

///////////////////////////////////////

template<typename T>
void MessageBodyP<T>::setPayload(T p)
{
    payload_ = std::move(p);
}

template<typename T>
const T& MessageBodyP<T>::getPayload() const
{
    return payload_;
}


///////////////////////////////////////
///////////////////////////////////////


template<typename T>
inline MessageP<T>::MessageP(
    MessageBodyP<T> body,
    SourceId id)
    : IMessage(std::move(id)),
    body_(std::move(body))
{
}

template<typename T>
inline std::shared_ptr<IMessage> MessageP<T>::clone() const
{
    return std::make_shared<MessageP<T>>(*this);
}

template<typename T>
inline std::shared_ptr<IMessage> MessageP<T>::cheapClone() const
{
    return std::make_shared<Message>(body_, sourceId());
}

///////////////////////////////////////

template<typename T>
inline const MessageBodyP<T>& MessageP<T>::body() const
{
    return body_;
}

template<typename T>
inline const MessageBody& MessageP<T>::getBody() const
{
    return body();
}
