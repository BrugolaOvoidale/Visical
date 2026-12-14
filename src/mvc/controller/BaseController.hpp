#pragma once
#include <memory>
#include <message_logger/MessageLogSink.hpp>


/**
 * @brief Base Controller class.
 *
 * BaseController serves as the foundation for all controller-like objects in the system.
 * It facilitates the attachment of a Logger to capture internal logs and
 * messages.
 */
class BaseController : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    BaseController(const std::shared_ptr<Logger>& logger = nullptr);

    ~BaseController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Performs cleanup operations before the object is destroyed.
     */
    void shutdown();

    /**
     * @brief Returns true if 'shutdown()' is not yet called.
     */
    bool isActive() const;

protected:
    // Subclasses must override this to release their own resources.
    virtual void shutdownImpl() = 0;

private:
    // Flag to track if this controller is shutted down.
    bool isActive_{ true };
};