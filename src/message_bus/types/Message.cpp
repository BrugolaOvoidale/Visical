#include "Message.hpp"
#include "../MessageTag.hpp"


IMessage::IMessage(SourceId id)
    : sourceId_(id),
    timestamp_(std::chrono::system_clock::now())
{
}

///////////////////////////////////////

SourceId IMessage::sourceId() const
{
    return sourceId_;
}

std::chrono::system_clock::time_point IMessage::timestamp() const
{
    return timestamp_;
}


///////////////////////////////////////
///////////////////////////////////////


MessageBody::MessageBody(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
    : tag_(&tag),
    context_(std::move(ctx)),
    logs_(std::move(logs))
{
}

std::shared_ptr<MessageBody> MessageBody::clone() const
{
	return std::make_shared<MessageBody>(*this);
}

///////////////////////////////////////

const IMessageTag& MessageBody::tag() const
{
    return *tag_;
}

const MessageContext& MessageBody::context() const
{
    return context_;
}

const std::vector<Log>& MessageBody::getLogs() const
{
    return logs_;
}


///////////////////////////////////////
///////////////////////////////////////


Message::Message(
    MessageBody body,
    SourceId id)
    : IMessage (std::move(id)),
    body_(std::move(body))
{
}

std::shared_ptr<IMessage> Message::clone() const
{
    return std::make_shared<Message>(*this);
}

///////////////////////////////////////

const MessageBody& Message::body() const
{
    return body_;
}

const MessageBody& Message::getBody() const
{
    return body();
}