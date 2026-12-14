#pragma once
#include <message_bus/MessageDispatcher.hpp>
#include <message_bus/types/MessageTaskP.hpp>


class MessageDispatcherProxy
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	MessageDispatcherProxy();

	virtual ~MessageDispatcherProxy() = default;


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	/**
	 * @brief Returns the dispatcher id.
	 */
	SourceId id() const;

	/**
	 * @brief Subscribes a class member function to a specific message tag.
	 * See 'MessageDispatcher::subscribe' for more details.
	 */
	template<typename MessageType, typename Class>
		requires std::derived_from<MessageType, IMessage>
	MessageSubscription<MessageType>& subscribe(
		const MessageTag<MessageType>& tag,
		void (Class::* method)(const MessageType&),
		Class* obj
	) const;

	/**
	 * @brief Subscribes a generic callable (lambda, functor) to a specific message tag.
	 * See 'MessageDispatcher::subscribe' for more details.
	 */
	template<typename MessageType, typename Callable>
		requires std::derived_from<MessageType, IMessage>
	MessageSubscription<MessageType>& subscribe(
		const MessageTag<MessageType>& tag,
		Callable&& fn
	) const;

	/**
	 * @brief Removes a previously registered class member subscription.
	 * See 'MessageDispatcher::unsubscribe' for more details.
	 */
	template<typename MessageType, typename Class>
		requires std::derived_from<MessageType, IMessage>
	void unsubscribe(
		const MessageTag<MessageType>& tag,
		void (Class::* method)(const MessageType&),
		Class* obj
	) const;

protected:
	// Protected convenience publish method to be used by derived classes,
	// allowing them to send messages through the dispatcher.
	template<typename MessageBodyType>
		requires std::derived_from<MessageBodyType, MessageBody>
	void publish(MessageBodyType message) const;

protected:
	std::shared_ptr<MessageDispatcher> msgDispatcher_;
};

#include "MessageDispatcherProxy.inl"
