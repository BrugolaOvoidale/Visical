#pragma once
#include "../CalibratedFrameSetPlugin.hpp"


/**
 * @brief Plugin for validating the max reprojection error on a calibrated frame-set.
 *
 * score = (maxRMSError - rmsError) / (maxRMSError - excellentRMSError)
 */
class FrameSetRMSErrorCheck : public Plugin<CalibratedFrameSet>
{
public:
    //-----------------------------------------------------------------------------
    // Structs and constants
    //-----------------------------------------------------------------------------

    /** @brief Default values for the plugin parameters */
    struct Defaults {
        static constexpr double excellentRMSError{ 0.5 };   // pixels
        static constexpr double maxRMSError{ 1.0 };         // pixels
    };

    static constexpr std::string_view ID{ "frame_set_rms_reproj_error" };
    static constexpr std::string_view NAME{ "Frame-set RMS Reprojection Error Check" };
    static constexpr std::string_view DESCRIPTION{
        R"(Checks frame-set RMS reprojection after calibration against configurable range.
        score = (maxRMSError - rmsError) / (maxRMSError - excellentRMSError)
        )"
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~FrameSetRMSErrorCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<FrameSetRMSErrorCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    FrameSetRMSErrorCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedFrameSet& calibratedSet,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;

public:
    // Threshold below which error is considered optimal. Valid range >= 0.0
    double excellentRMSError{ Defaults::excellentRMSError };

    // Threshold above which error is considered unacceptable. Valid range >= 0.0
    double maxRMSError{ Defaults::maxRMSError };
};
