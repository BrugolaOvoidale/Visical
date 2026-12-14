#include "MessageLogSink.hpp"
#include <message_logger/MessageLogger.hpp>


MessageLogSink::MessageLogSink(const std::shared_ptr<Logger>& logger)
    : LogSink(logger)
{
    if (logger)
    {
        std::shared_ptr<MessageLogger> messageLogger = std::dynamic_pointer_cast<MessageLogger>(logger);
        if (!messageLogger)
        {
            updateLogs(Log(
                "logger is not MessageLogger",
                Log::Level::WARNING
            ));
        }
    }
}

MessageLogSink::~MessageLogSink() = default;

/////////////////////////////////////////////////////////////////////////

void MessageLogSink::updateLogsMessage(const IMessage& msg) const
{
    if (auto messageLogger = std::dynamic_pointer_cast<MessageLogger>(getLogger()))
    {
        messageLogger->appendMessage(msg);
    }
}
