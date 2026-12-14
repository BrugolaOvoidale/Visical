#pragma once
#include <memory>
#include <message_logger/MessageLogSink.hpp>


/**
 * @brief Base Model class.
 *
 * BaseModel serves as the foundation for all model-like objects in the system.
 * It facilitates the attachment of a Logger to capture internal logs and
 * messages.
 */
class BaseModel : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a BaseModel with an optional logger.
     * @param logger A shared pointer to a Logger instance. Can be nullptr.
     */
    BaseModel(const std::shared_ptr<Logger>& logger = nullptr);

    virtual ~BaseModel();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Performs cleanup operations before the object is destroyed.
     * Subclasses should override this if they need to release their own resources.
     */
    virtual void shutdown();
};