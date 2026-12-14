#pragma once
#include "MessageTaskP.hpp"


template<typename T>
inline MessageTaskBodyP<T>::MessageTaskBodyP(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
	: MessageTaskBody(tag, std::move(ctx), MessageTaskBody::TaskStatus::PENDING, std::move(logs)),
    payload_(std::nullopt)
{
}

template<typename T>
inline MessageTaskBodyP<T>::MessageTaskBodyP(
    const IMessageTag& tag,
    MessageContext ctx,
    MessageTaskBody::TaskStatus s,
    std::optional<T> p,
    std::vector<Log> logs)
    : MessageTaskBody(tag, std::move(ctx), s, std::move(logs)),
    payload_(std::move(p))
{
}

template<typename T>
inline std::shared_ptr<MessageBody> MessageTaskBodyP<T>::clone() const
{
    return std::make_shared<MessageTaskBodyP<T>>(*this);
}

//////////////////////////////////////////////

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::rejected(
    const IMessageTag& tag,
    std::vector<Log> logs,
    MessageContext ctx)
{
    return { tag, std::move(ctx), MessageTaskBody::TaskStatus::REJECTED, std::nullopt, std::move(logs) };
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::rejected(
    const IMessageTag& tag,
    Log logs,
    MessageContext ctx)
{
    return rejected(tag, std::vector<Log>{ std::move(logs) }, std::move(ctx));
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::pending(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), MessageTaskBody::TaskStatus::PENDING, std::nullopt, std::move(logs) };
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::pending(
    const IMessageTag& tag,
    MessageContext ctx,
    Log logs)
{
    return pending(tag, std::move(ctx), std::vector<Log>{std::move(logs)});
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::started(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), MessageTaskBody::TaskStatus::STARTED, std::nullopt, std::move(logs) };
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::started(
    const IMessageTag& tag,
    MessageContext ctx,
    Log logs)
{
    return started(tag, std::move(ctx), std::vector<Log>{std::move(logs)});
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::success(
    const IMessageTag& tag,
    T payload,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), MessageTaskBody::TaskStatus::SUCCESS, std::move(payload), std::move(logs) };
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::success(
    const IMessageTag& tag,
    T payload,
    MessageContext ctx,
    Log logs)
{
    return started(tag, std::move(ctx), std::vector<Log>{std::move(logs)});
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::fail(
    const IMessageTag& tag,
    std::vector<Log> logs,
    MessageContext ctx)
{
    return { tag, std::move(ctx), MessageTaskBody::TaskStatus::FAIL, std::nullopt, std::move(logs) };
}

template<typename T>
inline MessageTaskBodyP<T> MessageTaskBodyP<T>::fail(
    const IMessageTag& tag,
    Log logs,
    MessageContext ctx)
{
    return fail(tag, std::vector<Log>{ std::move(logs) }, std::move(ctx));
}

//////////////////////////////////////////////

template<typename T>
inline const std::optional<T>& MessageTaskBodyP<T>::tryGetPayload() const
{
    return payload_;
}

template<typename T>
inline const T& MessageTaskBodyP<T>::getPayload() const
{
    return payload_.value();
}


////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////


template<typename T>
inline MessageTaskP<T>::MessageTaskP(
    MessageTaskBodyP<T> body,
    SourceId id)
    : IMessage(std::move(id)),
    body_(std::move(body))
{
}

template<typename T>
inline std::shared_ptr<IMessage> MessageTaskP<T>::clone() const
{
    return std::make_shared<MessageTaskP<T>>(*this);
}

template<typename T>
inline std::shared_ptr<IMessage> MessageTaskP<T>::cheapClone() const
{
    return std::make_shared<MessageTask>(body_, sourceId());
}

///////////////////////////////////////

template<typename T>
inline const MessageBody& MessageTaskP<T>::getBody() const
{
    return body();
}


template<typename T>
inline const MessageTaskBodyP<T>& MessageTaskP<T>::body() const
{
    return body_;
}
