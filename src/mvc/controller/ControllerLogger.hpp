#pragma once
#include <wx/event.h>
#include <message_logger/MessageLogger.hpp>


// Forward declarations
class LoggerView;


/**
 * @brief A specialized logger that bridges message data to a LoggerView UI component.
 *
 * Inherits from MessageLogger to handle both standard log entries and high-level
 * application messages.
 */
class ControllerLogger : public MessageLogger
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	/**
	 * @brief Constructs a controller linked to a specific view.
	 * @param view Pointer to the UI view that will display the logs.
	 * @param bufferSize Maximum number of log entries to retain in memory.
	 * @param messageBufferSize Maximum number of high-level messages to retain.
	 * @throws std::invalid_argument if view is nullptr
	 */
	ControllerLogger(
		LoggerView* view,
		size_t bufferSize = 1000,
		size_t messageBufferSize = 500
	);

	ControllerLogger() = default;


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	// See Logger for details.
	std::vector<size_t> appendLogs(std::vector<Log> logs) const override;

	// See MessageLogger for details.
	std::vector<size_t> appendMessage(std::vector<std::shared_ptr<IMessage>> msg) const override;

private:
	// Catch the event triggered by the view when a message is selected.
	void DoSelectMessage(const wxCommandEvent& event);
	void OnSelectMessage(const wxCommandEvent& event);

	// Catch the event triggered by the view when a messages are cleared.
	void DoClearMessages();
	void OnClearMessages(const wxCommandEvent& event);

private:
	// Pointer to the associated UI component.
	LoggerView* view_;
};
