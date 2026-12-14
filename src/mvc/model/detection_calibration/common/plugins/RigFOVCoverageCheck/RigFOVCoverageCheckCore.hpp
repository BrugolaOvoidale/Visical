#pragma once
#include <calibration/Board.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>
#include "RigFOVCoverageCheckDebug.hpp"
#include "../FOVCoverageCheck/FOVCoverageCheckCore.hpp"
#include "../MultiCameraHelpers.hpp"


/**
 * @brief Plugin for evaluating overlapping field-of-view (FOV) coverage across
 * required camera pairs in a multi-camera calibration rig.
 *
 * Resolves required camera pairs, estimates each pair's relative pose and
 * depth range from shared observations, computes bidirectional FOV overlap
 * regions, evaluates single-camera FOV coverage inside each overlap region,
 * and takes the weakest required pair as the overall rig quality score.
 *
 * Pair evaluation and coverage measurement:
 *
 * - Required pairs and gating: Resolves required camera pairs via
 *   resolveRequiredPairs and evaluates every pair. Pairs missing intrinsics,
 *   having no or fewer than minSharedFrameSets shared frame-sets, or having
 *   fewer than kMinToBoostrapPose usable pose samples are recorded with their
 *   status and keep their default score (0.0).
 * - Relative pose bootstrap (medoid): Samples up to kMaxPoseSamples frame-sets
 *   with poses in both cameras, computes relative transforms A->B (R, t) and
 *   depth (z) bounds, and picks the sample minimizing pairwise rotation angle
 *   plus baseline-normalized translation distance.
 * - Bidirectional overlap masks: Builds coarse grid overlap masks in both
 *   camera views across the observed depth range expanded by depthRangeMargin.
 *   If either mask has fewer than minOverlapAreaRatio * (kGridW * kGridH) active
 *   cells or fails makeOverlapRegion, the pair is marked as negligible
 *   overlap with a 0.0 score.
 * - Per-camera overlap coverage: Runs FOVCoverageCheckCore::compute on each
 *   camera's detected points within its overlap region and sets the pair score
 *   to min(scoreA, scoreB).
 *
 * Scoring:
 *
 * Overall rig quality is the minimum score across all evaluated required pairs
 * (weakest-link aggregation), or 0.0 if no pair results were produced:
 *
 *   pairScore = min(rA.score, rB.score)   (0.0 when status is not "ok")
 *   quality   = min over requiredPairs(pairScore)
 *
 * Because quality is the minimum across required pairs, a single poorly
 * covered or missing required pair lowers the entire rig score to that pair's
 * score.
 */
class RigFOVCoverageCheckCore
{
public:
    static constexpr std::string_view DESCRIPTION{
        "Evaluates overlapping FOV coverage across required camera pairs in a rig.\n\n"

        "Measurement:\n"
        "\t- Resolves required camera pairs and checks intrinsics, shared frame-sets,\n"
        "\t  and usable pose samples.\n"
        "\t- Bootstraps relative pose A->B via medoid over sampled shared poses and\n"
        "\t  tracks observed depth ranges.\n"
        "\t- Builds bidirectional overlap masks over depthRangeMargin, checks\n"
        "\t  minOverlapAreaRatio, and scores each camera with FOVCoverageCheckCore\n"
        "\t  restricted to the overlap region.\n\n"

        "Score:\n"
        "\t- Pair score is min(scoreA, scoreB) when valid (0.0 otherwise).\n"
        "\t- Rig quality is the minimum score across all required pairs:\n"
        "\t\tquality = min(pairScores)  (0.0 if empty)"
    };

    // minimum shared frame sets needed to bootstrap a relative pose
    static constexpr size_t kMinToBoostrapPose{ 5 };

    /** @brief Plugin parameters */
    struct Parameters : public FOVCoverageCheckCore::Parameters {

        /** @brief Default values for the plugin parameters */
        struct Defaults {
            static constexpr double depthRangeMargin{ 0.2 };
            static constexpr size_t minSharedFrameSets{ 5 };
            static constexpr double minOverlapAreaRatio{ 0.005 };
        };

        /**
         * @brief Validates parameter values and constraints.
         * @param params Parameter set to validate.
         * @throws std::invalid_argument if any parameter is out of range or invalid.
         */
        static void validate(const Parameters& params);

        // Inflate the overlap region. Valid range > 0.0
        double depthRangeMargin{ Defaults::depthRangeMargin };

        // Below this, an edge doesn't exist. Valid range >= kMinToBoostrapPose
        size_t minSharedFrameSets{ Defaults::minSharedFrameSets };

        // Below this the overlap is considered negligible. Valid range (0.0, 1.0]
        double minOverlapAreaRatio{ Defaults::minOverlapAreaRatio };
    };


    /** @brief Result bag of the plugin */
    struct Result {
        double score = 0.0;
        RigFOVCoverageCheckDebug debug;
    };


    /**
     * @brief Computes the rig FOV coverage score from shared observations.
     * @param sharedObs Shared observations grouped by camera pair.
     * @param cameras Calibrated cameras keyed by camera identifier.
     * @param params Coverage check configuration parameters.
     * @return Computed coverage result and debug information.
     */
    static Result compute(
        const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
        const std::unordered_map<std::string, CalibratedCamera>& cameras,
        const Parameters& params
    );
};
