#pragma once
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckDebug.hpp>


/**
 * @brief Computes a coverage score and optional debug artifacts from detected
 * point sets over a given domain.
 * 
 * Measures the largest uncovered gap between detected feature points and
 * normalizes it against the diagonal of the evaluated region so well-spread
 * detections across the sensor receive higher scores than clustered or
 * center-only detections.
 *
 * Coverage measurement:
 *
 * - Distance transform: All detected 2D points across the board sequence are
 *   rasterized into a region and transformed into a float distance map over
 *   domainSize, where each pixel holds its distance to the nearest detected point.
 * - Evaluation mask and reference scale: A border margin proportional to
 *   max(width, height) * borderExclusionRatio is excluded to avoid unreliable
 *   image edges. If validRegion is provided, the evaluation mask is intersected
 *   with validRegion, and the score's reference diagonal is computed from the
 *   bounding box of the border-trimmed valid region (otherwise from the full
 *   domain).
 * - Largest gap: The maximum distance value maxVal inside the final evaluation
 *   mask represents the worst-case (largest) distance from any detected point
 *   within the evaluated area.
 *
 * Scoring:
 *
 * The maximum gap distance is normalized by the reference diagonal and scaled
 * by coverageNormalizationFactor:
 *
 *   ratio      = (maxVal / referenceDiagonal) * coverageNormalizationFactor
 *   coverage   = 1.0 - ratio
 *   normScore  = (coverage - minCoverageThreshold) / (maxCoverageThreshold - minCoverageThreshold)
 *   quality    = clamp(normScore, 0.0, 1.0) * 100.0
 *
 * Larger gaps (higher maxVal) increase ratio, lower coverage (1.0 - ratio),
 * and reduce the [0, 100] quality score. Values outside [minCoverageThreshold,
 * maxCoverageThreshold] are clamped to [0.0, 100.0].
 */
class FOVCoverageCheckCore
{
public:
    static constexpr std::string_view DESCRIPTION{
        "Evaluates FOV spatial coverage across a sequence of detected boards.\n\n"

        "Measurement:\n"
        "- Computes a distance transform from all detected points over domainSize.\n"
        "- Excludes outer edges using borderExclusionRatio and intersects with validRegion when provided.\n"
        "- Finds the maximum distance (maxVal) within the evaluated mask as the largest uncovered gap, "
        "normalized by the reference region diagonal and coverageNormalizationFactor:\n"
        "\tratio = (maxVal / referenceDiagonal) * coverageNormalizationFactor\n\n"

        "Score (clamped to [0, 100]):\n"
        "\tnormScore = ((1.0 - ratio) - minCoverageThreshold) / (maxCoverageThreshold - minCoverageThreshold)\n"
        "\tquality   = clamp(normScore, 0.0, 1.0) * 100.0"
    };

    /** @brief Plugin parameters */
    struct Parameters {

        /** @brief Default values for the plugin parameters */
        struct Defaults {
            static constexpr double borderExclusionRatio{ 0.067 };
            static constexpr double coverageNormalizationFactor{ 2.5 };
            static constexpr double minCoverageThreshold{ 0.3 };
            static constexpr double maxCoverageThreshold{ 0.85 };
        };

        /**
         * @brief Validates parameter values and constraints.
         * @param params Parameter set to validate.
         * @throws std::invalid_argument if any parameter is out of range or invalid.
         */
        static void validate(const Parameters& params);

        // Fraction of the domain border excluded from coverage calculation.
        double borderExclusionRatio{ Defaults::borderExclusionRatio };

        // Scaling factor applied when normalizing coverage.
        double coverageNormalizationFactor{ Defaults::coverageNormalizationFactor };

        // Lower coverage threshold.
        double minCoverageThreshold{ Defaults::minCoverageThreshold };

        // Upper coverage threshold.
        double maxCoverageThreshold{ Defaults::maxCoverageThreshold };
    };

    /** @brief Result bag of the plugin */
    struct Result {
        static inline const CvImage BLANK_HEATMAP{ cv::Mat(100, 100, CV_8UC3, 0.0) };

        double score = 0.0;
        FOVCoverageCheckDebug debug{ BLANK_HEATMAP };
    };

    /**
     * @brief Computes FOV coverage over a domain from point sets.
     * @param points Collection of 2D point lists.
     * @param domainSize Size of the full 2D domain in pixels.
     * @param params Configuration parameters controlling the calculation.
     * @param validBox Optional region restricting evaluation to a sub-area.
     * @return Computed coverage score and associated debug data.
     */
    static Result compute(
        const std::vector<std::vector<cv::Point2f>>& points,
        const cv::Size& domainSize,
        const Parameters& params,
        const std::optional<CvRegion>& validBox = std::nullopt
    );
};