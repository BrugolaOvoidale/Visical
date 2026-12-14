#pragma once
#include <mvc/model/detection_calibration/common/plugins/ConnectivityCheck/ConnectivityCheckCore.hpp>
#include "../FrameSetSequencePlugin.hpp"


/**
 * @brief Plugin that checks the connectivity based on how many shared frame
 * sets connect camera pairs.
 * 
 * See ConnectivityCheckCore for more details.
 */
class ConnectivityCheck :   public Plugin<RigSequence, ConnectivityCheckDebug>,
                            public ConnectivityCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "rig_connectivity" };
    static constexpr std::string_view NAME { "Rig Connectivity Check" };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~ConnectivityCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<ConnectivityCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    ConnectivityCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const RigSequence& rigSequence,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
