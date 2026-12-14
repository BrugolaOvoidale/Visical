#pragma once
#include <map>
#include <shared_mutex>
#include <vector>
#include "board/EvaluatedBoard.hpp"
#include "IDetectionEvents.hpp"

/**
 * @brief Persistent store of detection results and their original (non
 * preprocessed) images. Every mutation is notified through IDetectionEvents.
 */
class DetectionRepository
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit DetectionRepository(const std::shared_ptr<IDetectionEvents>& events);

    ~DetectionRepository();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    DetectionMap::Id insert(
        const std::shared_ptr<DetectionResult>& result,
        const std::shared_ptr<const CvImage>& original
    );

    /** @brief Replaces a result keeping its Map Id. False if it was removed meanwhile. */
    bool replace(
        DetectionMap::Id id,
        const std::shared_ptr<DetectionResult>& result
    );

    /** @returns std::nullopt if 'id' is unknown. */
    std::optional<DetectionMap::Id> remove(DetectionMap::Id id);
    std::optional<DetectionMap::Id> remove(DetectionResult::Id id);

    /** @brief Clears without notifying (used when a whole session is discarded). */
    void clear();

    /** @brief Clears and notifies MSG_ALL_BOARDS_REMOVED. */
    void removeAll();

    DetectionMap::Info info() const;

    std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> originalImages() const;

    /** @brief Evaluated boards whose board is actually detected. */
    std::vector<std::shared_ptr<EvaluatedBoard>> detectedBoards() const;

private:
    std::shared_ptr<IDetectionEvents> events_;

    std::shared_ptr<DetectionMap> detections_;

    mutable std::shared_mutex imagesMutex_;
    std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> originalImages_;
};
