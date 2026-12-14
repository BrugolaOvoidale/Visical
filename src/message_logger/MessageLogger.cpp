#include "MessageLogger.hpp"
#include <message_bus/types/Message.hpp>


MessageLogger::MessageLogger(
	size_t bufferSize,
	size_t messageBufferSize)
	: Logger(bufferSize),
	messageBufferSize_(messageBufferSize),
	messageLogs_(std::make_unique<std::deque<std::shared_ptr<IMessage>>>())
{
	
}

/////////////////////////////////////////

std::vector<size_t> MessageLogger::appendMessage(std::vector<std::shared_ptr<IMessage>> msg) const
{
	const size_t bSize = messageBufferSize_.load();

	if (bSize == 0)
		return {};

	std::vector<size_t> poppedIndices;

	{
		std::unique_lock lock(msgMutex_);

		for (auto& m : msg)
		{
			if (messageLogs_->size() == bSize)
			{
				poppedIndices.push_back(messageLogs_->size() - 1);

				messageLogs_->pop_back();
			}

			messageLogs_->push_back(std::move(m));
		}
	}

	return poppedIndices;
}

std::vector<size_t> MessageLogger::appendMessage(std::shared_ptr<IMessage> msg) const
{
	return appendMessage(std::vector<std::shared_ptr<IMessage>>{ std::move(msg) });
}

std::vector<size_t> MessageLogger::appendMessage(const IMessage& msg) const
{
	return appendMessage(msg.cheapClone());
}

std::shared_ptr<IMessage> MessageLogger::getMessage(size_t index) const
{
	std::shared_lock lock(msgMutex_);
	
	if (index >= messageLogs_->size())
		return nullptr;

	return messageLogs_->at(index);
}

std::vector<std::shared_ptr<IMessage>> MessageLogger::getMessageLogs() const
{
	std::shared_lock lock(msgMutex_);

	return { messageLogs_->begin(), messageLogs_->end() };
}

void MessageLogger::clear()
{
	std::unique_lock lock(msgMutex_);

	messageLogs_->clear();
}
