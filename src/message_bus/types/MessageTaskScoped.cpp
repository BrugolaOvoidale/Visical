#include "MessageTaskScoped.hpp"
#include "../MessageDispatcher.hpp"


MessageTaskScoped::MessageTaskScoped(
    const IMessageTag& messageTag,
    const std::shared_ptr<MessageDispatcher>& messageBus,
    MessageContext ctx,
    std::vector<Log> logs)
    : messageTag_(&messageTag), messageBus_(messageBus), ctx_(std::move(ctx))
{
    status_ = MessageTaskBody::TaskStatus::PENDING;
    messageBus_->publish(MessageTaskBody::pending(messageTag, ctx_, std::move(logs)));
}

MessageTaskScoped::MessageTaskScoped(MessageTaskScoped&& other) noexcept
    : messageBus_(std::move(other.messageBus_)),
    messageTag_(other.messageTag_),
    status_(other.status_),
    ctx_(std::move(other.ctx_)),
    finalized_(other.finalized_)
{
    // Prevent the moved-from object from sending a fail on destruction
    other.finalized_ = true;
}

MessageTaskScoped::~MessageTaskScoped()
{
    if (!finalized_ && status_ != MessageTaskBody::TaskStatus::SUCCESS && status_ != MessageTaskBody::TaskStatus::FAIL)
    {
        messageBus_->publish(
            MessageTaskBody::fail(
                *messageTag_,
                { "Message id " + std::to_string(messageBus_->id().get()) + ", name " + std::string(messageTag_->name()) + ": operation incomplete", Log::Level::WARNING },
                ctx_
            )
        );
    }
}

MessageTaskScoped& MessageTaskScoped::operator=(MessageTaskScoped&& other) noexcept
{
    if (this != &other)
    {
        // Finalize current instance if needed
        if (!finalized_ &&
            status_ != MessageTaskBody::TaskStatus::SUCCESS &&
            status_ != MessageTaskBody::TaskStatus::FAIL)
        {
            messageBus_->publish(
                MessageTaskBody::fail(
                    *messageTag_,
                    { "Message id " + std::to_string(messageBus_->id().get()) + ", name " + std::string(messageTag_->name()) + ": operation incomplete", Log::Level::WARNING },
                    ctx_
                )
            );
        }

        messageBus_ = std::move(other.messageBus_);
        messageTag_ = other.messageTag_;
        status_ = other.status_;
        ctx_ = std::move(other.ctx_);
        finalized_ = other.finalized_;

        other.finalized_ = true;
    }
    return *this;
}

//////////////////////////////////////////////

void MessageTaskScoped::start(std::vector<Log> logs)
{
    if (status_ == MessageTaskBody::TaskStatus::PENDING)
    {
        messageBus_->publish(MessageTaskBody::started(*messageTag_, ctx_, std::move(logs)));
        status_ = MessageTaskBody::TaskStatus::STARTED;
    }
}

void MessageTaskScoped::start(Log logs)
{
    start(std::vector<Log>{std::move(logs)});
}

void MessageTaskScoped::complete(std::vector<Log> logs)
{
    if (finalized_)
        return;

    messageBus_->publish(MessageTaskBody::success(*messageTag_, ctx_, std::move(logs)));
    status_ = MessageTaskBody::TaskStatus::SUCCESS;
    finalized_ = true;
}

void MessageTaskScoped::complete(Log logs)
{
    complete(std::vector<Log>{std::move(logs)});
}

void MessageTaskScoped::abort(std::vector<Log> logs)
{
    if (finalized_)
        return;

    messageBus_->publish(MessageTaskBody::fail(*messageTag_, std::move(logs), ctx_));
    status_ = MessageTaskBody::TaskStatus::FAIL;
    finalized_ = true;
}

void MessageTaskScoped::abort(Log logs)
{
    abort(std::vector<Log>{std::move(logs)});
}

bool MessageTaskScoped::abortIf(bool condition, std::vector<Log> logs)
{
    if (condition)
    {
        abort(std::move(logs));
        return true;
    }
    return false;
}

bool MessageTaskScoped::abortIf(bool condition, Log logs)
{
    if (condition)
    {
        abort(std::move(logs));
        return true;
    }
    return false;
}