#include "MessageDispatcherProxy.hpp"


MessageDispatcherProxy::MessageDispatcherProxy()
{
	msgDispatcher_ = std::make_shared<MessageDispatcher>();
}

///////////////////////////////////////////////////////////

SourceId MessageDispatcherProxy::id() const
{
	return msgDispatcher_->id();
}