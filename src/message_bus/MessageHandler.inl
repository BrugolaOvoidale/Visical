#pragma once
#include "MessageHandler.hpp"


template<typename MessageType, typename Class>
    requires std::derived_from<MessageType, IMessage>
MemberHandler<MessageType, Class>::MemberHandler(
    Class* obj,
    void (Class::* method)(const MessageType&))
    : object_(obj), method_(method)
{
}

////////////////////////////////////////////////////

template<typename MessageType, typename Class>
    requires std::derived_from<MessageType, IMessage>
void MemberHandler<MessageType, Class>::call(const IMessage* msg)
{
    (object_->*method_)(*static_cast<const MessageType*>(msg));
}

template<typename MessageType, typename Class>
    requires std::derived_from<MessageType, IMessage>
bool MemberHandler<MessageType, Class>::matches(Class* obj, void (Class::* method)(const MessageType&)) const
{
    return obj == object_ && method == method_;
}


////////////////////////////////////////////////////


template<typename MessageType>
    requires std::derived_from<MessageType, IMessage>
LambdaHandler<MessageType>::LambdaHandler(std::function<void(const MessageType&)> fn)
    : fn_(std::move(fn))
{
}

template<typename MessageType>
    requires std::derived_from<MessageType, IMessage>
void LambdaHandler<MessageType>::call(const IMessage* msg)
{
    fn_(*static_cast<const MessageType*>(msg));
}