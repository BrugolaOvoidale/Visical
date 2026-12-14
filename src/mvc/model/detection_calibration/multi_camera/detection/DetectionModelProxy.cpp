#include "DetectionModelProxy.hpp"


DetectionModelProxy::DetectionModelProxy(const std::shared_ptr<DetectionModel>& model)
{
    if (!model)
    {
        throw std::invalid_argument("model is nullptr");
    }

    model_ = model;
}

///////////////////////////////////////////////////////////////////////////////

bool DetectionModelProxy::isSessionOn() const
{
    return model_->isSessionOn();
}

bool DetectionModelProxy::isLiveSession() const
{
    return model_->isLiveSession();
}

bool DetectionModelProxy::isStartingSession() const
{
    return model_->isStartingSession();
}

DetectionModel::SessionType DetectionModelProxy::sessionType() const
{
    return model_->sessionType();
}

std::optional<std::string> DetectionModelProxy::cameraId() const
{
    return model_->getWorkingCameraId();
}

DetectionMap::Info DetectionModelProxy::detections() const
{
    return model_->detections();
}

std::optional<DetectionMap::Id> DetectionModelProxy::removeDetection(DetectionMap::Id toRemoveId)
{
    return model_->removeDetectionResults(toRemoveId);
}

std::optional<DetectionMap::Id> DetectionModelProxy::removeDetection(DetectionResult::Id toRemoveId)
{
    return model_->removeDetectionResults(toRemoveId);
}

void DetectionModelProxy::removeAllDetections()
{
    return model_->removeAllDetectionsResults();
}

std::optional<std::shared_ptr<DetectionResult>> DetectionModelProxy::getLiveDetectionResult(DetectionResult::Id id) const
{
    return model_->getLiveDetectionResult(id);
}

std::shared_ptr<DetectionResult> DetectionModelProxy::getLatestLiveDetectionResult() const
{
    return model_->getLatestLiveDetectionResult();
}

std::vector<std::shared_ptr<EvaluatedBoard>> DetectionModelProxy::getDetectedBoards() const
{
    return model_->getDetectedBoards();
}

std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> DetectionModelProxy::getAllOriginalImages() const
{
    return model_->getAllOriginalImages();
}

std::shared_ptr<EvaluatedBoardSequence> DetectionModelProxy::getEvaluatedSequence() const
{
    return model_->getEvaluatedSequence();
}

ParameterOwnerProxy DetectionModelProxy::parameterOwner() const
{
    return ParameterOwnerProxy(model_);
}

MessageDispatcherProxy DetectionModelProxy::messageDispatcher() const
{
    return MessageDispatcherProxy(*std::static_pointer_cast<MessageDispatcherProxy>(model_));
}

DatasetEvaluationEngineProxy DetectionModelProxy::evaluationEngine() const
{
    return DatasetEvaluationEngineProxy(model_);
}
