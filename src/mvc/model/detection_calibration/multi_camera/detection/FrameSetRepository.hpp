#pragma once
#include <map>
#include <optional>
#include "IMultiCameraEvents.hpp"
#include "EvaluatedFrameSetMap.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionResult.hpp>


// Forward declarations
class DetectorPool;


/**
 * @brief Persistent store of evaluated frame sets. Every mutation is notified
 * through IMultiCameraEvents.
 */
class FrameSetRepository
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit FrameSetRepository(
        const std::shared_ptr<IMultiCameraEvents>& events,
        const std::shared_ptr<DetectorPool>& pool
    );

    ~FrameSetRepository();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    EvaluatedFrameSetMap::Id insert(const std::shared_ptr<EvaluatedFrameSet>& set);

    /** @brief Replaces the entry that has the same FrameSetMetadata::Id. False if it is gone. */
    bool update(const std::shared_ptr<EvaluatedFrameSet>& set);

    /** @returns std::nullopt if the entry does not exist. */
    std::optional<EvaluatedFrameSetMap::Id> remove(EvaluatedFrameSetMap::Id id);
    std::optional<EvaluatedFrameSetMap::Id> remove(FrameSetMetadata::Id id);

    /** @brief Clears silently (a whole session is discarded). */
    void clear();

    EvaluatedFrameSetMap::Info info() const;

    /** @brief The frame set that holds this monocular result, if any. */
    std::optional<FrameSetMetadata::Id> findFrameSetId(
        const std::string& cameraId,
        DetectionResult::Id detectionId
    ) const;

private:
    std::shared_ptr<IMultiCameraEvents> events_;

    std::shared_ptr<DetectorPool> detectorPool_;

    std::shared_ptr<EvaluatedFrameSetMap> map_;
};
