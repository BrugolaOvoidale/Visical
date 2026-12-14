#include "CameraRMSErrorCheck.hpp"
#include <stdexcept>


CameraRMSErrorCheck::CameraRMSErrorCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CameraRMSErrorCheck> CameraRMSErrorCheck::create(double threshold)
{
    struct Enabler : public CameraRMSErrorCheck
    {
        Enabler(double thr) : CameraRMSErrorCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CameraRMSErrorCheck::executeImpl(
    const CalibratedCamera& calibratedCamera,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    const double reprojError = calibratedCamera.reprojectionError();

    // quality = 1 when rms <= excellentReprojError (excellent)
    // quality = 0 when rms >= maxReprojError (unacceptable)
    double normalizedQuality = (maxReprojError - reprojError) / (maxReprojError - excellentReprojError);
    double quality = (std::clamp(normalizedQuality, 0.0, 1.0)) * 100.0;

    return executionResult(quality);
}

void CameraRMSErrorCheck::validateParameters() const
{
    if (excellentReprojError <= 0.0)
        throw std::invalid_argument("excellentReprojError must be positive");

    if (excellentReprojError >= maxReprojError)
        throw std::invalid_argument("excellentReprojError must be lesser than maxReprojError");
}

std::string CameraRMSErrorCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Reprojection error check failed";
    case EvaluationSeverity::CRITICAL:
        return "Camera reprojection error is too high";
    case EvaluationSeverity::WARNING:
        return "Camera reprojection error is slightly high";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}