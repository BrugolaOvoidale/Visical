#pragma once
#include <logger/LogSink.hpp>


// Forward declarations
class MessageLogger;
class IMessage;


/**
 * @brief Specialization of 'LogSink' class to also handle messages.
 */
class MessageLogSink : public LogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MessageLogSink(const std::shared_ptr<Logger>& logger = nullptr);

    ~MessageLogSink();

protected:
    // Submits a single message to the logger.
    void updateLogsMessage(const IMessage& msg) const;
};