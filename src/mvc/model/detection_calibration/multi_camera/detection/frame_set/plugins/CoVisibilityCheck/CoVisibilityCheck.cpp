#include "CoVisibilityCheck.hpp"
#include <calibration/Board.hpp>


CoVisibilityCheck::CoVisibilityCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CoVisibilityCheck> CoVisibilityCheck::create(double threshold)
{
    struct Enabler : public CoVisibilityCheck
    {
        Enabler(double thr) : CoVisibilityCheck(thr) {}
	};

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CoVisibilityCheck::executeImpl(
    const std::shared_ptr<DetectionFrameSetResult>& frameSetResult,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (!frameSetResult)
        return executionFailed("frameSetResult is nullptr");

    const size_t excellentCameras = frameSetResult->frameSet().size();

    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = frameSetResult->frameSet();
    if (frameSet.empty())
    {
        return executionFailed("There are no boards in the frame set");
    }

    // 1. Collect all cameras that successfully detected the board
    std::vector<std::string> detectedViews;
    detectedViews.reserve(frameSet.size());

    for (const auto& [cameraId, detection] : frameSet)
    {
        if (detection->evaluatedBoard()->object()->isDetected())
            detectedViews.push_back(cameraId);
    }

    const size_t coVisibilityCount = detectedViews.size();

    // 2. Early exits
    if (coVisibilityCount == 0)
    {
        return executionResult(
            0.0,
            std::make_shared<CoVisibilityCheckDebug>()
        );
    }

    // 3. Compute quality score
    // quality = 1 when coVisibilityCount >= excellentCameras (excellent)
    // quality = 0 when coVisibilityCount <= minCameras (unacceptable)
    double normalizedQuality = 0.0;

    if (excellentCameras > minCameras)
    {
        normalizedQuality =
            (static_cast<double>(coVisibilityCount) - static_cast<double>(minCameras)) /
            (static_cast<double>(excellentCameras) - static_cast<double>(minCameras));
    }
    else
    {
        // No quality interval: all cameras are already at the minimum threshold.
        normalizedQuality = coVisibilityCount >= excellentCameras ? 1.0 : 0.0;
    }

    const double quality = std::clamp(normalizedQuality, 0.0, 1.0) * 100.0;

    // 4. Return results
    return executionResult(
        quality,
        std::make_shared<CoVisibilityCheckDebug>(std::move(detectedViews))
    );
}

void CoVisibilityCheck::validateParameters() const
{
    if (minCameras == 0)
    {
        throw std::invalid_argument("minCameras must be > 0");
    }
}

std::string CoVisibilityCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Co-visibility check failed";
    case EvaluationSeverity::CRITICAL:
        return "Co-visibility is low";
    case EvaluationSeverity::WARNING:
        return "Co-visibility is slightly low";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}