#include "MessageTask.hpp"


MessageTaskBody::MessageTaskBody(
    const IMessageTag& tag,
    MessageContext ctx,
    TaskStatus s,
    std::vector<Log> logs)
    : MessageBody(tag, std::move(ctx), std::move(logs)),
    status_(s)
{
}

std::shared_ptr<MessageBody> MessageTaskBody::clone() const
{
    return std::make_shared<MessageTaskBody>(*this);
}

//////////////////////////////////////////////

MessageTaskBody MessageTaskBody::rejected(
    const IMessageTag& tag,
    std::vector<Log> logs,
    MessageContext ctx)
{
    return { tag, std::move(ctx), TaskStatus::REJECTED, std::move(logs) };
}

MessageTaskBody MessageTaskBody::rejected(
    const IMessageTag& tag,
    Log logs,
    MessageContext ctx)
{
    return rejected(tag, std::vector<Log>{ std::move(logs) }, std::move(ctx));
}

MessageTaskBody MessageTaskBody::pending(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), TaskStatus::PENDING, std::move(logs) };
}

MessageTaskBody MessageTaskBody::pending(
    const IMessageTag& tag,
    MessageContext ctx,
    Log logs)
{
    return pending(tag, std::move(ctx), std::vector<Log>{ std::move(logs) });
}

MessageTaskBody MessageTaskBody::started(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), TaskStatus::STARTED, std::move(logs) };
}

MessageTaskBody MessageTaskBody::started(
    const IMessageTag& tag,
    MessageContext ctx,
    Log logs)
{
    return started(tag, std::move(ctx), std::vector<Log>{ std::move(logs) });
}

MessageTaskBody MessageTaskBody::success(
    const IMessageTag& tag,
    MessageContext ctx,
    std::vector<Log> logs)
{
    return { tag, std::move(ctx), TaskStatus::SUCCESS, std::move(logs) };
}

MessageTaskBody MessageTaskBody::success(
    const IMessageTag& tag,
    MessageContext ctx,
    Log logs)
{
    return started(tag, std::move(ctx), std::vector<Log>{ std::move(logs) });
}

MessageTaskBody MessageTaskBody::fail(
    const IMessageTag& tag,
    std::vector<Log> logs,
    MessageContext ctx)
{
    return { tag, std::move(ctx), TaskStatus::FAIL, std::move(logs) };
}

MessageTaskBody MessageTaskBody::fail(
    const IMessageTag& tag,
    Log logs,
    MessageContext ctx)
{
    return fail(tag, std::vector<Log>{ std::move(logs) }, std::move(ctx));
}

//////////////////////////////////////////////

MessageTaskBody::TaskStatus MessageTaskBody::status() const
{
    return status_;
}


////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////


MessageTask::MessageTask(
    MessageTaskBody body,
    SourceId id)
    : IMessage(std::move(id)),
    body_(std::move(body))
{
}

std::shared_ptr<IMessage> MessageTask::clone() const
{
    return std::make_shared<MessageTask>(*this);
}

///////////////////////////////////////

const MessageTaskBody& MessageTask::body() const
{
    return body_;
}

const MessageBody& MessageTask::getBody() const
{
    return body();
}
