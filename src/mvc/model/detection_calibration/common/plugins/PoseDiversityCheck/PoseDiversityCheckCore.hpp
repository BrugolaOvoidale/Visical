#pragma once
#include <calibration/Board.hpp>
#include <calibration/calibrator/CalibratedCamera.hpp>
#include "PoseDiversityCheckDebug.hpp"
#include "../MultiCameraHelpers.hpp"


/**
 * @brief Plugin for evaluating relative board pose diversity across
 * multi-camera pairs using shared observations.
 *
 * Resolves required camera pairs, filters shared frame-sets where both cameras
 * observe the board within a target tilt range, measures the angular spread of
 * valid board surface normals in camera A's frame, and scores each pair by its
 * minor normal spread.
 *
 * Pose diversity measurement:
 *
 * - Pair resolution and validation: Resolves required camera pairs from all
 *   known cameras and sharedObs. Pairs missing camera intrinsics or having no
 *   shared frame-sets are recorded with their status and default score.
 * - Tilt filtering and normal collection: For each shared observation pair,
 *   viewTilt evaluates per-camera tilt and surface normal. Observations where
 *   both camera tilts fall within [minTilt, maxTilt] (converted from degrees
 *   to radians) have their normals in camera A's frame collected as usable
 *   samples.
 * - Normal spread: When at least minUsableObs usable frame-sets are collected,
 *   normalSpread computes major and minor spread values (and majorAxis) from
 *   the usable normals in camera A's frame.
 *
 * Scoring:
 *
 * Each valid pair's score is derived from its minor normal spread normalized by
 * targetSpread and clamped to [0, 100]:
 *
 *   pairScore = clamp(minorSpread / targetSpread, 0.0, 1.0) * 100.0
 *
 * Pairs that do not reach minUsableObs keep their initial score (0.0 in
 * compute()). The overall plugin quality is the weakest (minimum) score across
 * all evaluated required pairs (or 0.0 if pairResults is empty).
 */
class PoseDiversityCheckCore
{
public:
    static constexpr std::string_view DESCRIPTION{
        "Evaluates board pose diversity across multi-camera pairs from shared observations.\n\n"

        "Measurement:\n"
        "\t- Resolves required camera pairs and checks intrinsics and shared frame-sets.\n"
        "\t- Filters observations where both cameras' tilts lie within [minTilt, maxTilt].\n"
        "\t- Computes surface normal spread (major and minor) in camera A's frame when\n"
        "\t  usable frame-sets are greater than or equal to minUsableObs.\n\n"

        "Pair score (clamped to [0, 100]):\n"
        "\tpairScore = clamp(minorSpread / targetSpread, 0.0, 1.0) * 100.0\n\n"

        "Overall score:\n"
        "\t- Minimum (weakest) pair score across required pairs, or 0.0 if none exist."
    };

    /** @brief Plugin parameters */
    struct Parameters {

        /** @brief Default values for the plugin parameters */
        struct Defaults {
            static constexpr double minTilt{ 10.0 };
            static constexpr double maxTilt{ 65.0 };
            static constexpr size_t minUsableObs{ 5 };
            static constexpr double targetSpread{ 0.20 };
        };

        /**
         * @brief Validates parameter values and constraints.
         * @param params Parameter set to validate.
         * @throws std::invalid_argument if any parameter is out of range or invalid.
         */
        static void validate(const Parameters& params);

        // Below: PnP tilt ambiguity/flips [°].
        double minTilt{ Defaults::minTilt };

        // Above: foreshortened, corners degrade [°].
        double maxTilt{ Defaults::maxTilt };

        // Covariance of fewer samples is meaningless
        size_t minUsableObs{ Defaults::minUsableObs };

        // std-dev of the board normal (~rad, ~11.5) along the
        // WEAKER principal axis that earns a full score
        double targetSpread{ Defaults::targetSpread };
    };

    /** @brief Result bag of the plugin */
    struct Result {
        double score = 0.0;
        PoseDiversityCheckDebug debug;
    };

    /**
     * @brief Computes pose diversity from shared multi-camera observations and
     * calibrated cameras.
     * @param sharedObs Shared board observations grouped by camera pair.
     * @param cameras Calibrated cameras keyed by camera identifier.
     * @param params Evaluation thresholds and target spread settings.
     * @return Computed diversity score and debug data.
     */
    static Result compute(
        const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
        const std::unordered_map<std::string, CalibratedCamera>& cameras,
        const Parameters& params
    );
};
