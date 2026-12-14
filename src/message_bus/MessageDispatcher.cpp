#include "MessageDispatcher.hpp"
#include <strong_id/IdAllocator.hpp>


static IdAllocator<int> gAllocator;

/////////////////////////////////////////

MessageDispatcher::MessageDispatcher()
	: id_(gAllocator.allocate())
{
	worker_.start();
}

/////////////////////////////////////////

void MessageDispatcher::shutdown()
{
	worker_.shutdown();
}

SourceId MessageDispatcher::id() const
{
	return id_;
}

void MessageDispatcher::publish(MessageBody messageBody)
{
	std::shared_ptr<MessageBus<Message>> bus = getBus<Message>(messageBody.tag());

	Message message(std::move(messageBody), id());

	worker_.enqueueTask([bus = std::move(bus), message = std::move(message)]() mutable {
		bus->publish(message);
		});
}

void MessageDispatcher::publish(MessageTaskBody messageBody)
{
	std::shared_ptr<MessageBus<MessageTask>> bus = getBus<MessageTask>(messageBody.tag());

	MessageTask message(std::move(messageBody), id());

	worker_.enqueueTask([bus = std::move(bus), message = std::move(message)]() mutable {
		bus->publish(message);
		});
}
