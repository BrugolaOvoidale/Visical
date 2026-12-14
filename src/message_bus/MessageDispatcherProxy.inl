#pragma once
#include "MessageDispatcherProxy.hpp"


template<typename MessageType, typename Class>
    requires std::derived_from<MessageType, IMessage>
inline MessageSubscription<MessageType>& MessageDispatcherProxy::subscribe(
    const MessageTag<MessageType>& tag,
    void(Class::* method)(const MessageType&),
    Class* obj) const
{
    return msgDispatcher_->subscribe(tag, method, obj);
}

template<typename MessageType, typename Callable>
    requires std::derived_from<MessageType, IMessage>
inline MessageSubscription<MessageType>& MessageDispatcherProxy::subscribe(
    const MessageTag<MessageType>& tag,
    Callable&& fn) const
{
    return msgDispatcher_->subscribe(tag, std::forward<Callable>(fn));
}

template<typename MessageType, typename Class>
    requires std::derived_from<MessageType, IMessage>
inline void MessageDispatcherProxy::unsubscribe(
    const MessageTag<MessageType>& tag,
    void(Class::* method)(const MessageType&),
    Class* obj) const
{
    return msgDispatcher_->unsubscribe(tag, method, obj);
}

//////////////////////////////////////////////////////////////////////

template<typename MessageBodyType>
    requires std::derived_from<MessageBodyType, MessageBody>
inline void MessageDispatcherProxy::publish(MessageBodyType messageBody) const
{
    return msgDispatcher_->publish(std::move(messageBody));
}