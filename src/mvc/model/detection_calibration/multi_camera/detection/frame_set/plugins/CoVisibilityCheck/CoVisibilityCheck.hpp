#pragma once
#include "CoVisibilityCheckDebug.hpp"
#include "../FrameSetPlugin.hpp"


/**
 * @brief Plugin for evaluating multi-camera co-visibility of a calibration
 * board within a detection frame set.
 *
 * Counts how many cameras in the frame set successfully detect the board and
 * linearly maps that count against a minimum and reference camera threshold to
 * produce a [0, 100] quality score.
 *
 * Co-visibility measurement:
 *
 * - Frame set inspection: Iterates over all entries in frameSetResult->frameSet(),
 *   recording camera IDs where the board is marked detected.
 * - Target reference count: Uses the total number of cameras in the frame set
 *   (excellentCameras) as the upper reference count against minCameras.
 *
 * Scoring:
 *
 * If coVisibilityCount is 0, quality is 0.0. Otherwise, when excellentCameras
 * is greater than minCameras:
 *
 *   normalizedQuality = (coVisibilityCount - minCameras) / (excellentCameras - minCameras)
 *   quality           = clamp(normalizedQuality, 0.0, 1.0) * 100.0
 *
 * When excellentCameras is less than or equal to minCameras, normalizedQuality is
 * 1.0 if coVisibilityCount is at least excellentCameras, and 0.0 otherwise.
 */
class CoVisibilityCheck : public Plugin<std::shared_ptr<DetectionFrameSetResult>, CoVisibilityCheckDebug>
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    /** @brief Default values for the plugin parameters */
    struct Defaults {
        static constexpr size_t minCameras{ 2 };
        static constexpr size_t excellentCameras{ 3 };
    };

    static constexpr std::string_view ID{ "covisibility" };
    static constexpr std::string_view NAME{ "Co-visibility Check" };
    static constexpr std::string_view DESCRIPTION{
        "Evaluates multi-camera co-visibility of a board across a frame set.\n\n"
        "Measurement:\n"
        "\t- Counts cameras in the frame set where the board is detected (coVisibilityCount).\n"
        "\t- Compares coVisibilityCount against minCameras and the frame set size\n"
        "\t  (excellentCameras).\n\n"
        "Score (clamped to [0, 100]):\n"
        "\t- Returns 0.0 when coVisibilityCount is 0.\n"
        "\t- Linearly interpolates between minCameras (0.0) and excellentCameras (1.0)\n"
        "\t  when excellentCameras > minCameras:\n"
        "\t\tnormalizedQuality = (coVisibilityCount - minCameras) / (excellentCameras - minCameras)\n"
        "\t\tquality = clamp(normalizedQuality, 0.0, 1.0) * 100.0\n"
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CoVisibilityCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CoVisibilityCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    CoVisibilityCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const std::shared_ptr<DetectionFrameSetResult>& frameSetResult,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;

public:
    // Threshold below which covisibility is considered unacceptable. Valid range > 0
    size_t minCameras{ Defaults::minCameras };
};
