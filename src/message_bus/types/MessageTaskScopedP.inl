#pragma once
#include "MessageTaskScopedP.hpp"


template<typename T>
inline MessageTaskScopedP<T>::MessageTaskScopedP(
    const IMessageTag& messageTag,
    const std::shared_ptr<MessageDispatcher>& messageBus,
    MessageContext ctx,
    std::vector<Log> logs)
    : messageTag_(&messageTag)
{
    messageBus_ = messageBus;
    ctx_ = std::move(ctx);
    status_ = MessageTaskBody::TaskStatus::PENDING;
    finalized_ = false;
    messageBus_->publish(MessageTaskBodyP<T>::pending(messageTag, ctx_, std::move(logs)));
}

template<typename T>
inline MessageTaskScopedP<T>::MessageTaskScopedP(MessageTaskScopedP&& other) noexcept
    : messageBus_(std::move(other.messageBus_)),
    messageTag_(other.messageTag_),
    status_(other.status_),
    ctx_(std::move(other.ctx_)),
    finalized_(other.finalized_)
{
    // Prevent the moved-from object from sending a fail on destruction
    other.finalized_ = true;
}

template<typename T>
inline MessageTaskScopedP<T>::~MessageTaskScopedP()
{
    if (!finalized_ && status_ != MessageTaskBody::TaskStatus::SUCCESS && status_ != MessageTaskBody::TaskStatus::FAIL)
    {
        messageBus_->publish(
            MessageTaskBodyP<T>::fail(
                *messageTag_,
                { "Message id " + std::to_string(messageBus_->id().get()) + ", name " + std::string(messageTag_->name()) + ": operation incomplete", Log::Level::WARNING },
                ctx_
            )
        );
    }
}

template<typename T>
inline MessageTaskScopedP<T>& MessageTaskScopedP<T>::operator=(MessageTaskScopedP<T>&& other) noexcept
{
    if (this != &other)
    {
        // Finalize current instance if needed
        if (!finalized_ && status_ != MessageTaskBody::TaskStatus::SUCCESS && status_ != MessageTaskBody::TaskStatus::FAIL)
        {
            messageBus_->publish(
                MessageTaskBodyP<T>::fail(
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

template<typename T>
inline void MessageTaskScopedP<T>::start(std::vector<Log> logs)
{
    if (status_ == MessageTaskBody::TaskStatus::PENDING)
    {
        messageBus_->publish(MessageTaskBodyP<T>::started(*messageTag_, ctx_, std::move(logs)));
        status_ = MessageTaskBody::TaskStatus::STARTED;
    }
}

template<typename T>
inline void MessageTaskScopedP<T>::start(Log logs)
{
    start(std::vector<Log>{std::move(logs)});
}

template<typename T>
inline void MessageTaskScopedP<T>::complete(T payload, std::vector<Log> logs)
{
    if (finalized_)
        return;

    messageBus_->publish(MessageTaskBodyP<T>::success(*messageTag_, std::move(payload), ctx_, std::move(logs)));
    status_ = MessageTaskBody::TaskStatus::SUCCESS;
    finalized_ = true;
}

template<typename T>
inline void MessageTaskScopedP<T>::complete(T payload, Log logs)
{
    complete(std::vector<Log>{std::move(logs)});
}

template<typename T>
inline void MessageTaskScopedP<T>::abort(std::vector<Log> logs)
{
    if (finalized_)
        return;

    messageBus_->publish(MessageTaskBodyP<T>::fail(*messageTag_, std::move(logs), ctx_));
    status_ = MessageTaskBody::TaskStatus::FAIL;
    finalized_ = true;
}

template<typename T>
inline void MessageTaskScopedP<T>::abort(Log logs)
{
    abort(std::vector<Log>{std::move(logs)});
}

template<typename T>
inline bool MessageTaskScopedP<T>::abortIf(bool condition, std::vector<Log> logs)
{
    if (condition)
    {
        abort(std::move(logs));
        return true;
    }
    return false;
}

template<typename T>
inline bool MessageTaskScopedP<T>::abortIf(bool condition, Log logs)
{
    if (condition)
    {
        abort(std::move(logs));
        return true;
    }
    return false;
}
