#pragma once
#include "../CameraModelPlugin.hpp"


/**
 * @brief Plugin for validating the RMS error on a calibrated camera.
 */
class CameraRMSErrorCheck : public Plugin<CalibratedCamera>
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    /** @brief Default values for the plugin parameters */
    struct Defaults {
        static constexpr double excellentReprojError{ 0.5 };    // pixels
        static constexpr double maxReprojError{ 1.0 };          // pixels
    };

    static constexpr std::string_view ID{ "camera_rms_reproj_error" };
    static constexpr std::string_view NAME{ "Camera Reprojection Error Check" };
    static constexpr std::string_view DESCRIPTION{
        "(Checks RMS reprojection error after calibration against configurable range.\n"
        "score = (maxReprojError - reprojError) / (maxReprojError - excellentReprojError)"
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CameraRMSErrorCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<CameraRMSErrorCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    CameraRMSErrorCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedCamera& calibratedCamera,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;

public:
    // Threshold below which error is considered optimal. Valid range >= 0.0
    double excellentReprojError{ Defaults::excellentReprojError };

    // Threshold above which error is considered unacceptable. Valid range >= 0.0
    double maxReprojError{ Defaults::maxReprojError };
};
