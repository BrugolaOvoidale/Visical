#pragma once
#include <mvc/model/detection_calibration/common/plugins/RigFOVCoverageCheck/RigFOVCoverageCheckCore.hpp>
#include "../CalibratedRigPlugin.hpp"


/**
 * @brief Per-rig plugin that evaluates how well the common (overlapping)
 * field-of-view of a multi-camera rig is covered by board observations.
 *
 * See RigFOVCoverageCheckCore for more details;
 */
class CalibratedRigFOVCoverageCheck :   public Plugin<CalibratedRigSequence, RigFOVCoverageCheckDebug>,
                                        public RigFOVCoverageCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "calibrated_rig_fov_coverage" };
    static constexpr std::string_view NAME { "Rig FOV Coverage Check (Calibrated)" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CalibratedRigFOVCoverageCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CalibratedRigFOVCoverageCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    CalibratedRigFOVCoverageCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedRigSequence& rig,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
