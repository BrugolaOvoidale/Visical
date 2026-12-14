#include "CameraFOVCoverageCheck.hpp"


CameraFOVCoverageCheck::CameraFOVCoverageCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<CameraFOVCoverageCheck> CameraFOVCoverageCheck::create(double threshold)
{
    struct Enabler : public CameraFOVCoverageCheck
    {
        Enabler(double thr) : CameraFOVCoverageCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

void CameraFOVCoverageCheck::validateParameters() const
{
    FOVCoverageCheckCore::Parameters::validate(*this);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> CameraFOVCoverageCheck::executeImpl(
    const CalibratedCamera& calibratedCamera,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    try
    {
        const std::vector<CalibratedBoard>& calibratedBoards = calibratedCamera.calibratedBoards();

        if (calibratedBoards.empty())
        {
            return executionResult(
                0.0,
                std::make_shared<FOVCoverageCheckDebug>(FOVCoverageCheckCore::Result::BLANK_HEATMAP)
            );
        }

        std::vector<std::vector<cv::Point2f>> imagePoints;
        imagePoints.reserve(calibratedBoards.size());

        for (const auto& c : calibratedBoards)
        {
            const Board& b = c.board();

            if (!b.isDetected())
                continue;

            imagePoints.push_back(b.imagePoints());
        }

        // Validate inputs
        if (imagePoints.empty())
            return executionFailed("Observation points invalid");

        const cv::Size imageSize = calibratedBoards.front().board().image().size();

        FOVCoverageCheckCore::Result result = FOVCoverageCheckCore::compute(imagePoints, imageSize, *this);

        // 6) Return result using same thresholds
        return executionResult(
            result.score,
            std::make_shared<FOVCoverageCheckDebug>(std::move(result.debug))
        );
    }
    catch (const std::exception& ex)
    {
        return executionFailed(std::string("Error in CameraFOVCoverageCheck: ") + ex.what());
    }
}

std::string CameraFOVCoverageCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "FOV check failed";
    case EvaluationSeverity::CRITICAL:
        return "Field of view is not covered by board images";
    case EvaluationSeverity::WARNING:
        return "Field of view is not enough covered by board images";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}
