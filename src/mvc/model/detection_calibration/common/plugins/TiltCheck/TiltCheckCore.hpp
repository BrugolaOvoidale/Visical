#pragma once
#include <memory>
#include <string_view>
#include "TiltCheckDebug.hpp"


// Forward declarations
class Board;


/**
 * @brief Computes a tilt coverage score from slant and pan angle variations
 * across a set of detected boards.
 * 
 * Extracts board poses, filters out duplicate poses and boards without poses,
 * maps slant and pan magnitudes to individual scores, and aggregates the top
 * views into a [0, 100] sequence quality score so calibration benefits from
 * varied viewing angles.
 *
 * Tilt measurement:
 *
 * - Deduplication and pose filtering: Boards without a pose are skipped. Among
 *   boards with poses, later views matching an earlier board's pose are marked
 *   as DUPLICATED and excluded from score aggregation.
 * - Angle extraction and normalization: Rotation matrices are converted to
 *   Euler angles (pitch, yaw, roll in degrees), with slant derived from wrapped
 *   pitch and pan derived from wrapped yaw in [-180, 180]. Each angle's
 *   absolute magnitude is capped at maxAngleCap and scaled to angleScalingTarget:
 *
 *     normAngle = (min(|angle|, maxAngleCap) / maxAngleCap) * angleScalingTarget
 *
 * - Per-board angle scores: normSlant and normPan are each passed through
 *   computeSingleScore(...) using scoreExponent and scoreAdjustmentMultiplier.
 *
 * Scoring:
 *
 * Slant and pan scores are sorted descending and the top min(minImages, N)
 * entries are summed and divided by minImages (so fewer valid unique poses
 * than minImages still scale against the target count):
 *
 *   slantScore = sum(topSlantScores[0 .. numUsed - 1]) / minImages
 *   panScore   = sum(topPanScores[0 .. numUsed - 1]) / minImages
 *
 * The weighted slant and pan components are combined and clamped to [0, 100]:
 *
 *   quality = clamp(slantScore * slantWeight + panScore * panWeight, 0.0, 1.0) * 100.0
 */
class TiltCheckCore
{
public:
    static constexpr std::string_view DESCRIPTION{
        "Evaluates board tilt (slant and pan) diversity across detected boards.\n\n"

        "Measurement:\n"
        "\t- Skips duplicate poses and boards without poses.\n"
        "\t- Converts board poses to Euler angles, wraps pitch (slant) and yaw (pan),\n"
        "\t  caps magnitudes at maxAngleCap, and scales to angleScalingTarget.\n"
        "\t- Computes per-board slant and pan scores via computeSingleScore.\n\n"

        "Score (clamped to [0, 100]):\n"
        "\t- Sorts slant and pan scores descending, sums up to min(minImages, validCount), "
        "and divides each total by minImages.\n"
        "\t- Combines weighted slantScore and panScore:\n"
        "\t\tquality = clamp((slantScore * slantWeight) + (panScore * panWeight), 0.0, 1.0) * 100.0"
    };

    /** @brief Plugin parameters */
    struct Parameters {

        /** @brief Default values for the plugin parameters */
        struct Defaults {
            static constexpr double maxAngleCap{ 75.0 };
            static constexpr double angleScalingTarget{ 90.0 };
            static constexpr double scoreExponent{ 90.0 };
            static constexpr double scoreAdjustmentMultiplier{ 1.05 };
            static constexpr size_t minImages{ 4 };
            static constexpr double slantWeight{ 0.5 };
            static constexpr double panWeight{ 0.5 };
        };

        /**
         * @brief Validates parameter values and constraints.
         * @param params Parameter set to validate.
         * @throws std::invalid_argument if any parameter is out of range or invalid.
         */
        static void validate(const Parameters& params);

        // Maximum angle (degrees) considered useful.
        double maxAngleCap{ Defaults::maxAngleCap };

        // Normalization factor for angle distribution.
        double angleScalingTarget{ Defaults::angleScalingTarget };

        // Steepness of the scoring decay curve.
        double scoreExponent{ Defaults::scoreExponent };

        // Buffer for threshold comparisons.
        double scoreAdjustmentMultiplier{ Defaults::scoreAdjustmentMultiplier };

        // Minimum images required for a valid evaluation.
        size_t minImages{ Defaults::minImages };

        // Influence of Slant variation on final score.
        double slantWeight{ Defaults::slantWeight };

        // Influence of Pan variation on final score.
        double panWeight{ Defaults::panWeight };
    };

    /** @brief Result bag of the plugin */
    struct Result {
        double score = 0.0;
        TiltCheckDebug debug;
    };

    /**
     * @brief Computes the tilt evaluation result from a list of boards.
     * @param boards Collection of shared pointers to detected boards.
     * @param parameters Configuration parameters for the evaluation.
     * @return Computed score and debug details.
     */
    static Result compute(
        const std::vector<std::shared_ptr<Board>>& boards,
        const Parameters& parameters   
    );
};