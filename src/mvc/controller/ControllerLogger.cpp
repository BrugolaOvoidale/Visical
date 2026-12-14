#include "ControllerLogger.hpp"
#include <wx/app.h>
#include <gui_elements/logger/LoggerView.hpp>
#include <message_bus/types/Message.hpp>


ControllerLogger::ControllerLogger(
	LoggerView* view,
	size_t bufferSize,
	size_t messageBufferSize)
	: MessageLogger(bufferSize, messageBufferSize),
	view_(view)
{
	if (!view_)
		throw std::invalid_argument("view is nullptr");

	view_->Bind(EVT_SELECT_MESSAGE, &ControllerLogger::OnSelectMessage, this);
	view_->Bind(EVT_CLEAR_MESSAGES, &ControllerLogger::OnClearMessages, this);
}

////////////////////////////////////////////////////////////

std::vector<size_t> ControllerLogger::appendLogs(std::vector<Log> logs) const
{
	std::vector<size_t> poppedIndices = Logger::appendLogs(logs);

	wxTheApp->CallAfter([this, logs = std::move(logs), poppedIndices]() {

		for (size_t idx : poppedIndices) view_->RemoveLog(idx);

		for (const auto& l : logs) view_->UpdateLogs(l);

		});

	return poppedIndices;
}

std::vector<size_t> ControllerLogger::appendMessage(std::vector<std::shared_ptr<IMessage>> msg) const
{
	std::vector<size_t> poppedIndices = MessageLogger::appendMessage(msg);

	wxTheApp->CallAfter([this, msg = std::move(msg), poppedIndices]() {

		for (size_t idx : poppedIndices) view_->RemoveMessage(idx);

		for (const auto& m : msg) view_->UpdateMessage(m);

		});

	return poppedIndices;
}

////////////////////////////////////////////////////////////

void ControllerLogger::DoSelectMessage(const wxCommandEvent& event)
{
	std::shared_ptr<IMessage> msg = getMessage(event.GetInt());
	if (!msg)
		return;

	const MessageBody& body = msg->getBody();

	view_->UpdateMessageLogs(body.getLogs());
	view_->UpdateMessageContext(body.context().getAttributes());
}

void ControllerLogger::OnSelectMessage(const wxCommandEvent& event)
{
	DoSelectMessage(event);
}

void ControllerLogger::DoClearMessages()
{
	clear();
}

void ControllerLogger::OnClearMessages(const wxCommandEvent& event)
{
	DoClearMessages();
}