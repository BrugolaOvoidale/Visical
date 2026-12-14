#include "FrameSetRMSErrorCheck.hpp"
#include <algorithm>
#include <stdexcept>


FrameSetRMSErrorCheck::FrameSetRMSErrorCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<FrameSetRMSErrorCheck> FrameSetRMSErrorCheck::create(double threshold)
{
    struct Enabler : public FrameSetRMSErrorCheck
    {
        Enabler(double thr) : FrameSetRMSErrorCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> FrameSetRMSErrorCheck::executeImpl(
    const CalibratedFrameSet& calibratedSet,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (calibratedSet.isDropped())
        return executionNotApplicable("Frame is dropped");

    const double rmsError = calibratedSet.RMSerror();

    // quality = 1 when rms <= excellentRMSError (excellent)
    // quality = 0 when rms >= maxRMSError (unacceptable)
    double normalizedQuality = (maxRMSError - rmsError) / (maxRMSError - excellentRMSError);
    double quality = (std::clamp(normalizedQuality, 0.0, 1.0)) * 100.0;

    return executionResult(quality);
}

void FrameSetRMSErrorCheck::validateParameters() const
{
    if (excellentRMSError <= 0.0)
        throw std::invalid_argument("excellentRMSError must be positive");

    if (excellentRMSError >= maxRMSError)
        throw std::invalid_argument("excellentRMSError must be lesser than maxRMSError");
}

std::string FrameSetRMSErrorCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Reprojection error check failed";
    case EvaluationSeverity::CRITICAL:
        return "Frame-set reprojection error is too high";
    case EvaluationSeverity::WARNING:
        return "Frame-set reprojection error is slightly high";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}