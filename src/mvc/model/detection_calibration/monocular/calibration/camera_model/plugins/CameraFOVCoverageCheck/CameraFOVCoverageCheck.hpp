#pragma once
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckDebug.hpp>
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckCore.hpp>
#include "../CameraModelPlugin.hpp"


/**
 * @brief Plugin for validating spatial distribution of observation points.
 *
 * See FOVCoverageCheckCore for more details
 */
class CameraFOVCoverageCheck :  public Plugin<CalibratedCamera, FOVCoverageCheckDebug>,
                                public FOVCoverageCheckCore::Parameters
{
public:
    //-----------------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------------

    static constexpr std::string_view ID { "fov_coverage_camera" };
    static constexpr std::string_view NAME { "FOV Coverage Check (Camera)" };
    static constexpr std::string_view DESCRIPTION { FOVCoverageCheckCore::DESCRIPTION };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CameraFOVCoverageCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CameraFOVCoverageCheck> create(double threshold = DEFAULT_THRESHOLD);

    void validateParameters() const override;

private:
    // Private constructor to ensure instantiation via factory methods.
    CameraFOVCoverageCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedCamera& calibratedCamera,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults = {}
    ) const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;
};
