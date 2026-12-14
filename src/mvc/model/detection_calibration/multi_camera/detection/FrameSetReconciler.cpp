#include "FrameSetReconciler.hpp"
#include <format>


FrameSetReconciler::FrameSetReconciler(
    const std::shared_ptr<FrameSetRepository>& repository,
    const std::shared_ptr<const FrameSetAssembler>& assembler,
    const std::shared_ptr<FrameSetSequenceService>& sequence,
    const std::shared_ptr<const DetectorPool>& detectors)
    : repository_(repository),
    assembler_(assembler),
    sequence_(sequence),
    detectors_(detectors)
{
}

void FrameSetReconciler::sequenceChanged()
{
    sequence_->invalidate();
    sequence_->scheduleReEvaluateAll();
}

std::optional<FrameSetMetadata::Id> FrameSetReconciler::findFrameSetId(
    const std::string& cameraId,
    DetectionMap::Id mapId) const
{
    const auto detector = detectors_->get(cameraId);
    if (!detector)
        return std::nullopt;

    const std::optional<DetectionResult::Id> detectionId = detector->detections().findId(mapId);
    if (!detectionId.has_value())
        return std::nullopt;

    return repository_->findFrameSetId(cameraId, detectionId.value());
}

TaskResult FrameSetReconciler::onDetectionUpdated(const std::string& cameraId, const DetectionMap::Entry& entry)
{
    const std::optional<FrameSetMetadata::Id> frameSetId = findFrameSetId(cameraId, entry.first);
    if (!frameSetId.has_value())
    {
        return { true, Log(
            std::format("DetectionMap::Id {} does not map to any FrameSetMetadata::Id", entry.first.get()),
            Log::Level::INFO) };
    }

    try
    {
        std::shared_ptr<EvaluatedFrameSet> oldSet = repository_->info().at(frameSetId.value());

        repository_->update(assembler_->withCamera(oldSet, cameraId, entry.second));
    }
    catch (const std::exception& ex)
    {
        return { true, Log(
                std::format("There is no set with FrameSetMetadata::Id {}", frameSetId->get()),
                Log::Level::INFO)
        };
    }

    // NOTE: like the original, the sequence is not re-evaluated here.
    return true;
}

TaskResult FrameSetReconciler::onDetectionRemoved(const std::string& cameraId, const DetectionMap::Entry& entry)
{
    const std::optional<FrameSetMetadata::Id> frameSetId = repository_->findFrameSetId(cameraId, entry.second->id());

    std::optional<std::shared_ptr<EvaluatedFrameSet>> oldSet;
    if (frameSetId.has_value())
    {
        try { oldSet = repository_->info().at(frameSetId.value()); } catch (...) { }
    }

    if (!oldSet.has_value())
    {
        // The frame set is already gone (it was removed from here): only the sequence is stale.
        sequenceChanged();
        return true;
    }

    const std::shared_ptr<EvaluatedFrameSet> rebuilt = assembler_->withoutCamera(oldSet.value(), cameraId);

    const bool updated = rebuilt
        ? repository_->update(rebuilt)
        : repository_->remove(frameSetId.value()).has_value();

    if (updated)
        sequenceChanged();

    return true;
}

TaskResult FrameSetReconciler::onAllDetectionsRemoved(const std::string& cameraId)
{
    for (const auto& [_, evalSet] : repository_->info().getAll())
    {
        const std::shared_ptr<EvaluatedFrameSet> rebuilt = assembler_->withoutCamera(evalSet, cameraId);

        if (rebuilt)
            repository_->update(rebuilt);
        else
            repository_->remove(evalSet->object()->frameSetMetadata()->id());
    }

    sequenceChanged();

    return true;
}
