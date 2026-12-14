#pragma once
#include <utility>
#include <string>
#include <memory>
#include <vector>
#include <set>
#include <map>
#include <calibration/calibrator/CalibratedFrameSet.hpp>
#include <frame_set/FrameSet.hpp>


// Forward declarations.
class Board;
class DetectionResult;
class DetectionFrameSetResult;


/**
 * @brief Helper utilities for multi-camera observations.
 */
class MultiCameraHelpers
{
public:
    // Ordered key identifying a camera pair by camera names.
    using PairKey = std::pair<std::string, std::string>;

    /**
     * @brief Pair of board observations for the same frame set across two
     * cameras.
     */
    struct SharedObs
    {
        // Board observation from the first camera in the pair.
        std::shared_ptr<Board> a;

        // Board observation from the second camera in the pair.
        std::shared_ptr<Board> b;
    };

    /**
     * @brief Extracts the detected board from a detection result if present.
     * @param det Detection result to inspect.
     * @return Shared pointer to the detected board, or nullptr if none is available.
     */
    static std::shared_ptr<Board> detectedBoard(const std::shared_ptr<DetectionResult>& det);

    /**
     * @brief Resolves which camera pairs must be well covered.
     *
     * Pairs that co-occur in at least minSharedFrameSets frame-sets are marked
     * as expected because they share an overlapping view. Isolated cameras with
     * no partner meeting the threshold get all of their pairs included so they
     * score 0 and fail rather than disappearing from aggregate results.
     *
     * Limitation: An uncaptured pair between two otherwise connected cameras is
     * not flagged here because full graph connectivity is outside this function's
     * scope.
     *
     * @param allCams Set of all camera identifiers present.
     * @param sharedObs Shared board observations indexed by camera pair.
     * @param minSharedFrameSets Minimum number of shared frame-sets required for an expected pair.
     * @return List of required camera pairs.
     */
    static std::vector<PairKey> resolveRequiredPairs(
        const std::set<std::string>& allCams,
        const std::map<PairKey, std::vector<SharedObs>>& sharedObs,
        size_t minSharedFrameSets = 3
    );

    /**
     * @brief Collects shared board observations and camera names from detection
     * frame-set results.
     * @param frameSets Detection frame-set results to process.
     * @param sharedObs Output map receiving shared observations per camera pair.
     * @param allCams Output set receiving all observed camera names.
     */
    static void collectSharedObservations(
        const std::vector<std::shared_ptr<DetectionFrameSetResult>>& frameSets,
        std::map<PairKey, std::vector<SharedObs>>& sharedObs,
        std::set<std::string>& allCams
    );

    /**
     * @brief Collects shared board observations and camera names from calibrated
     * frame sets.
     * @param frameSets Calibrated frame sets keyed by frame-set ID.
     * @param sharedObs Output map receiving shared observations per camera pair.
     * @param allCams Output set receiving all mapped camera names.
     * @param cameraIdToString Lookup map translating CameraId values to camera names.
     */
    static void collectSharedObservations(
        const std::map<FrameSetId, CalibratedFrameSet>& frameSets,
        std::map<PairKey, std::vector<SharedObs>>& sharedObs,
        std::set<std::string>& allCams,
        const std::unordered_map<CameraId, std::string>& cameraIdToString
    );
};