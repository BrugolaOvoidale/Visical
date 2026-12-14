#pragma once
#include <memory>
#include <logger/Log.hpp>


// Forward declarations
class Logger;


/**
 * @brief LogSink class.
 *
 * LogSink serves as the foundation for all objects that acts as log sinks in the system.
 * It facilitates the attachment of a Logger to capture internal logs.
 */
class LogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    LogSink(const std::shared_ptr<Logger>& logger = nullptr);

    ~LogSink();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Associates a logger with this model.
     * @param logger The logger instance to attach.
     */
    void attachLogger(const std::shared_ptr<Logger>& logger);

    /** @brief Removes the current logger association. */
    void detachLogger();

    /** @brief Returns the currently attached logger, or nullptr if none exists. */
    const std::shared_ptr<Logger>& getLogger() const;

protected:
    // Submits a single log entries to the attached logger.
    void updateLogs(std::vector<Log> logs) const;
    void updateLogs(Log logs) const;

private:
    // Shared reference to the logging system.
    std::shared_ptr<Logger> logger_;
};