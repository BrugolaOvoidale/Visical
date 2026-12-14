#include "RMSErrorCheck.hpp"
#include <algorithm>
#include <stdexcept>


RMSErrorCheck::RMSErrorCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<RMSErrorCheck> RMSErrorCheck::create(double threshold)
{
    struct Enabler : public RMSErrorCheck
    {
        Enabler(double thr) : RMSErrorCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> RMSErrorCheck::executeImpl(
    const CalibratedBoard& calibratedBoard,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const double rmsError = calibratedBoard.RMSerror();

    // quality = 1 when rms <= excellentRMSError (excellent)
    // quality = 0 when rms >= maxRMSError (unacceptable)
    double normalizedQuality = (maxRMSError - rmsError) / (maxRMSError - excellentRMSError);
    double quality = (std::clamp(normalizedQuality, 0.0, 1.0)) * 100.0;

    return executionResult(quality);
}

void RMSErrorCheck::validateParameters() const
{
    if (excellentRMSError <= 0.0)
        throw std::invalid_argument("excellentRMSError must be positive");

    if (excellentRMSError >= maxRMSError)
        throw std::invalid_argument("excellentRMSError must be lesser than maxRMSError");
}

std::string RMSErrorCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Reprojection error check failed";
    case EvaluationSeverity::CRITICAL:
        return "Board reprojection error is too high";
    case EvaluationSeverity::WARNING:
        return "Board reprojection error is slightly high";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}