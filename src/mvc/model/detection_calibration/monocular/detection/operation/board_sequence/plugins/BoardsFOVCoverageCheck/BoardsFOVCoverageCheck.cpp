#include "BoardsFOVCoverageCheck.hpp"


BoardsFOVCoverageCheck::BoardsFOVCoverageCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(FOVCoverageCheckCore::DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<BoardsFOVCoverageCheck> BoardsFOVCoverageCheck::create(double threshold)
{
    struct Enabler : public BoardsFOVCoverageCheck
    {
        Enabler(double thr) : BoardsFOVCoverageCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

void BoardsFOVCoverageCheck::validateParameters() const
{
    FOVCoverageCheckCore::Parameters::validate(*this);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> BoardsFOVCoverageCheck::executeImpl(
    const std::vector<std::shared_ptr<Board>>& boards,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (boards.empty())
    {
        return executionResult(
            0.0,
            std::make_shared<FOVCoverageCheckDebug>(FOVCoverageCheckCore::Result::BLANK_HEATMAP)
        );
    }

    std::vector<std::vector<cv::Point2f>> imagePoints;
    imagePoints.reserve(boards.size());

    for (const auto& board : boards)
    {
        if (!board->isDetected())
            continue;

        imagePoints.push_back(board->imagePoints());
    }

    // Validate inputs
    if (imagePoints.empty())
        return executionFailed("Observation points invalid");

    const cv::Size imageSize = boards.front()->image().size();

    FOVCoverageCheckCore::Result result = FOVCoverageCheckCore::compute(imagePoints, imageSize, *this);

    return executionResult(
        result.score,
        std::make_shared<FOVCoverageCheckDebug>(
            std::move(result.debug)
        )
    );
}

std::string BoardsFOVCoverageCheck::getMessageForSeverity(EvaluationSeverity severity) const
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
