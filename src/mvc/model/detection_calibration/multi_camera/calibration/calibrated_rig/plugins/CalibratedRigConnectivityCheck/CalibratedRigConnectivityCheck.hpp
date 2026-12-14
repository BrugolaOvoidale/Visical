#pragma once
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckCore.hpp>
#include "../CalibratedRigPlugin.hpp"


/**
 * @brief Plugin for evaluating multi-camera graph connectivity and overlap
 * strength across shared board observations.
 * 
 * See ConnectivityCheckCore for more details.
 */
class CalibratedRigConnectivityCheck :  public Plugin<CalibratedRigSequence, ConnectivityCheckDebug>,
                                        public ConnectivityCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "calibrated_rig_connectivity" };
    static constexpr std::string_view NAME { "Rig Connectivity Check (Calibrated)" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CalibratedRigConnectivityCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CalibratedRigConnectivityCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    CalibratedRigConnectivityCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedRigSequence& rig,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
