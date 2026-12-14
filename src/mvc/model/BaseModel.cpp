#include "BaseModel.hpp"
#include <message_logger/MessageLogger.hpp>


BaseModel::BaseModel(const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger)
{
}

BaseModel::~BaseModel()
{
    shutdown();
}

/////////////////////////////////////////////////////////////////////////

void BaseModel::shutdown()
{
}
