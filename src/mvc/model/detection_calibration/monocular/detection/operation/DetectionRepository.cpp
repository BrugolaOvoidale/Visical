#include "DetectionRepository.hpp"

DetectionRepository::DetectionRepository(const std::shared_ptr<IDetectionEvents>& events)
    : events_(events),
    detections_(std::make_shared<DetectionMap>())
{
}

DetectionRepository::~DetectionRepository() = default;

/////////////////////////////////////////////////////////////////

DetectionMap::Id DetectionRepository::insert(
    const std::shared_ptr<DetectionResult>& result,
    const std::shared_ptr<const CvImage>& original)
{
    const DetectionMap::Id assignedId = detections_->insert(result, result->id());

    {
        std::unique_lock lock(imagesMutex_);
        originalImages_[assignedId] = original;
    }

    events_->boardStored({ assignedId, result });
    return assignedId;
}

bool DetectionRepository::replace(DetectionMap::Id id, const std::shared_ptr<DetectionResult>& result)
{
    const bool replaced = detections_->replace(id, result, result->id());
    if (replaced)
        events_->boardUpdated({ id, result });
    return replaced;
}

std::optional<DetectionMap::Id> DetectionRepository::remove(DetectionMap::Id id)
{
    if (!detections_->contains(id))
        return std::nullopt;

    const std::shared_ptr<DetectionResult> removed = detections_->at(id);
    const std::optional<DetectionMap::Id> next = detections_->remove(id);

    {
        std::unique_lock lock(imagesMutex_);
        originalImages_.erase(id);
    }

    events_->boardRemoved({ id, removed });

    return next;
}

std::optional<DetectionMap::Id> DetectionRepository::remove(DetectionResult::Id id)
{
    const std::optional<DetectionMap::Id> mapId = detections_->findId(id);
    if (!mapId.has_value())
        return std::nullopt;

    return remove(mapId.value());
}

void DetectionRepository::clear()
{
    detections_->clear();

    std::unique_lock lock(imagesMutex_);
    originalImages_.clear();
}

void DetectionRepository::removeAll()
{
    clear();
    events_->allBoardsRemoved();
}

DetectionMap::Info DetectionRepository::info() const
{
    return DetectionMap::Info(detections_);
}

std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> DetectionRepository::originalImages() const
{
    std::shared_lock lock(imagesMutex_);
    return originalImages_;
}

std::vector<std::shared_ptr<EvaluatedBoard>> DetectionRepository::detectedBoards() const
{
    std::vector<std::shared_ptr<EvaluatedBoard>> boards;

    for (const auto& entry : detections_->getAll())
    {
        const std::shared_ptr<EvaluatedBoard>& e = entry.second->evaluatedBoard();
        if (e->object()->isDetected())
            boards.push_back(e);
    }

    return boards;
}
