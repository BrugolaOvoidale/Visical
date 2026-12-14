#pragma once
#include "../CalibratedBoardPlugin.hpp"


/**
 * @brief Plugin for validating the RMS reprojection error on a calibrated board.
 */
class RMSErrorCheck : public Plugin<CalibratedBoard>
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

    static constexpr std::string_view ID{ "rms_reproj_error" };
    static constexpr std::string_view NAME{ "RMS Reprojection Error Check" };
    static constexpr std::string_view DESCRIPTION{
        "Checks RMS reprojection after calibration against configurable range.\n"
        "score = (maxRMSError - rmsError) / (maxRMSError - excellentRMSError"
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~RMSErrorCheck() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create a plugin instance.
     * @param threshold Initial score threshold.
     * @return A shared pointer to the newly created plugin.
     */
    static std::shared_ptr<RMSErrorCheck> create(double threshold = DEFAULT_THRESHOLD);

private:
    // Private constructor to ensure instantiation via factory methods.
    RMSErrorCheck(double threshold);

    std::shared_ptr<PluginResult> executeImpl(
        const CalibratedBoard& calibratedBoard,
        const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const override;

    void validateParameters() const override;

    std::string getMessageForSeverity(EvaluationSeverity severity) const override;

public:
    // Threshold below which error is considered optimal. Valid range >= 0.0
    double excellentRMSError{ Defaults::excellentRMSError };

    // Threshold above which error is considered unacceptable. Valid range >= 0.0
    double maxRMSError{ Defaults::maxRMSError };
};
