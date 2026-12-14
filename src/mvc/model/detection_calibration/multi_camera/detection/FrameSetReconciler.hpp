#pragma once
#include "DetectorPool.hpp"
#include "FrameSetAssembler.hpp"
#include "FrameSetRepository.hpp"
#include "FrameSetSequenceService.hpp"


/**
 * @brief Keeps the frame sets consistent when a monocular detector changes its
 * own results (re-detection, board removed, all boards removed).
 *
 * The three handlers share one shape: locate the frame set -> rebuild it with the
 * camera's new state -> store it -> invalidate the sequence. Each one returns the
 * TaskResult expected by the message-task machinery.
 */
class FrameSetReconciler
{
public:
    FrameSetReconciler(
        const std::shared_ptr<FrameSetRepository>& repository,
        const std::shared_ptr<const FrameSetAssembler>& assembler,
        const std::shared_ptr<FrameSetSequenceService>& sequence,
        const std::shared_ptr<const DetectorPool>& detectors
    );

    TaskResult onDetectionUpdated(const std::string& cameraId, const DetectionMap::Entry& entry);
    TaskResult onDetectionRemoved(const std::string& cameraId, const DetectionMap::Entry& entry);
    TaskResult onAllDetectionsRemoved(const std::string& cameraId);

    /** @brief Frame set that holds the result a camera's detector keeps under 'mapId'. */
    std::optional<FrameSetMetadata::Id> findFrameSetId(const std::string& cameraId, DetectionMap::Id mapId) const;

private:
    void sequenceChanged();

private:
    std::shared_ptr<FrameSetRepository> repository_;

    std::shared_ptr<const FrameSetAssembler> assembler_;

    std::shared_ptr<FrameSetSequenceService> sequence_;

    std::shared_ptr<const DetectorPool> detectors_;
};
