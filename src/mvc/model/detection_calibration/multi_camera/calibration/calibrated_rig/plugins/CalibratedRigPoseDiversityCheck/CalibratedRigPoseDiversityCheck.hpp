#pragma once
#include <mvc/model/detection_calibration/common/plugins/PoseDiversityCheck/PoseDiversityCheckCore.hpp>
#include "../CalibratedRigPlugin.hpp"


/**
 * @brief Evaluate relative board pose diversity across
 * multi-camera pairs using shared observations.
 * 
 * See PoseDiversityCheckCore for more details.
 */
class CalibratedRigPoseDiversityCheck : public Plugin<CalibratedRigSequence, PoseDiversityCheckDebug>,
                                        public PoseDiversityCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "calibrated_rig_pose_diversity" };
    static constexpr std::string_view NAME { "Rig Pose Diversity Check (Calibrated)" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CalibratedRigPoseDiversityCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CalibratedRigPoseDiversityCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    CalibratedRigPoseDiversityCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedRigSequence& rig,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
