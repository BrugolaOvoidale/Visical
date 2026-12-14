#pragma once
#include "../FrameSetSequencePlugin.hpp"
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckCore.hpp>


/**
 * @brief Per-rig plugin that evaluates how well the common (overlapping)
 * field-of-view of a multi-camera rig is covered by board observations.
 *
 * See RigFOVCoverageCheckCore for more details;
 */
class RigFOVCoverageCheck : public Plugin<RigSequence, RigFOVCoverageCheckDebug>,
                            public RigFOVCoverageCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "rig_fov_coverage" };
    static constexpr std::string_view NAME { "Rig FOV Coverage Check" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~RigFOVCoverageCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<RigFOVCoverageCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    RigFOVCoverageCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const RigSequence& rigSequence,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
