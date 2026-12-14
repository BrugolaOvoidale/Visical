#include "BaseController.hpp"
#include "ControllerLogger.hpp"


BaseController::BaseController(const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger)
{
}

BaseController::~BaseController()
{
    shutdown();
}

/////////////////////////////////////////////////////////////////////////

void BaseController::shutdown()
{
    if (!isActive())
        return;

    isActive_ = false;

    shutdownImpl();
}

bool BaseController::isActive() const
{
    return isActive_;
}
