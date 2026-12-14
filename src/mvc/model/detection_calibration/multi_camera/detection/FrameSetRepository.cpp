#include "FrameSetRepository.hpp"
#include "DetectorPool.hpp"
#include "DetectionFrameSetResult.hpp"


FrameSetRepository::FrameSetRepository(
    const std::shared_ptr<IMultiCameraEvents>& events,
    const std::shared_ptr<DetectorPool>& pool)
    : events_(events),
    detectorPool_(pool),
    map_(std::make_shared<EvaluatedFrameSetMap>())
{
}

FrameSetRepository::~FrameSetRepository() = default;

//////////////////////////////////////////////////////////////////

EvaluatedFrameSetMap::Id FrameSetRepository::insert(const std::shared_ptr<EvaluatedFrameSet>& set)
{
    const EvaluatedFrameSetMap::Id id = map_->insert(set, set->object()->frameSetMetadata()->id());

    events_->frameSetStored({ id, set });

    return id;
}

bool FrameSetRepository::update(const std::shared_ptr<EvaluatedFrameSet>& set)
{
    const FrameSetMetadata::Id frameSetId = set->object()->frameSetMetadata()->id();

    const std::optional<EvaluatedFrameSetMap::Id> mapId = map_->findId(frameSetId);
    if (!mapId.has_value())
        return false;

    const bool replaced = map_->replace(mapId.value(), set, frameSetId);
    if (replaced)
        events_->frameSetUpdated({ mapId.value(), set });

    return replaced;
}

std::optional<EvaluatedFrameSetMap::Id> FrameSetRepository::remove(EvaluatedFrameSetMap::Id id)
{
    if (!map_->contains(id))
        return std::nullopt;

    const std::shared_ptr<EvaluatedFrameSet> removed = map_->at(id);
    const std::optional<EvaluatedFrameSetMap::Id> next = map_->remove(id);

    events_->frameSetRemoved({ id, removed });
    return next;
}

std::optional<EvaluatedFrameSetMap::Id> FrameSetRepository::remove(FrameSetMetadata::Id id)
{
    const std::optional<EvaluatedFrameSetMap::Id> mapId = map_->findId(id);
    if (!mapId.has_value())
        return std::nullopt;

    return remove(mapId.value());
}

void FrameSetRepository::clear()
{
    map_->clear();
}

EvaluatedFrameSetMap::Info FrameSetRepository::info() const
{
    return EvaluatedFrameSetMap::Info(map_);
}

std::optional<FrameSetMetadata::Id> FrameSetRepository::findFrameSetId(
    const std::string& cameraId,
    DetectionResult::Id detectionId) const
{
    std::shared_ptr<DetectionModel> detector = detectorPool_->get(cameraId);
    if (!detector)
        return std::nullopt;

    std::optional<DetectionMap::Id> monocularMapId = detector->detections().findId(detectionId);
    if (!monocularMapId.has_value())
        return std::nullopt;

    for (const auto& [_, evalSet] : map_->getAll())
    {
        const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = evalSet->object()->frameSet();

        const auto it = frameSet.find(cameraId);
        if (it != frameSet.end() && it->second->id() == detectionId)
            return evalSet->object()->frameSetMetadata()->id();
    }

    return std::nullopt;
}
