#include "OverexposureCheck.hpp"


OverexposureCheck::OverexposureCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<OverexposureCheck> OverexposureCheck::create(double threshold)
{
    struct Enabler : public OverexposureCheck
    {
        Enabler(double thr) : OverexposureCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> OverexposureCheck::executeImpl(
    const std::shared_ptr<Board>& board,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (!board->isDetected())
    {
        return executionNotApplicable("Cannot evaluate a non-detected board");
    }

    const CvImage& image = board->image();
    const cv::Size imageSize = image.size();
    const CvRegion boardRegion = board->boardContour().toRegion(true);
    const cv::Rect boardRegionBB = boardRegion.boundingBox();

    // 1. Compute full (unclipped) board area, needed as the reference
    // for the visibility ratio below, before any clipping happens.
    const double boardArea = boardRegion.areaCenter();

    if (boardArea <= 0.0)
    {
        return executionFailed("Board region invalid");
    }

    // 2. Clip board region to image bounds
    const cv::Rect imageRect(0, 0, imageSize.width, imageSize.height);
    const cv::Rect clippedBB = boardRegionBB & imageRect;

    if (clippedBB.width <= 0 || clippedBB.height <= 0)
    {
        return executionFailed("Board region entirely outside image bounds");
    }

    // Intersect the actual region (not just its bounding box) with the image.
    const CvRegion clippedBoardRegion = boardRegion.intersect(imageRect);
    const double clippedBoardArea = clippedBoardRegion.areaCenter();

    const double visibleRatio = clippedBoardArea / boardArea;

    if (visibleRatio < minVisibleAreaRatio)
    {
        return executionFailed(
            "Board region visibility (" + std::to_string(visibleRatio * 100.0) +
            "%) below required threshold"
        );
    }

    // 3. Reduce domain to the clipped region
    CvImage boardImage = board->image().reduceDomain(clippedBoardRegion).toGray();

    // 4. Threshold to find overexposed pixels
    CvRegion overexpRegion = boardImage.threshold(minThreshold, maxThreshold);

    // 5. Compute overexposed area
    double areaOverexp = overexpRegion.areaCenter();

    // 6. Compute ratio and quality, based on the visible (clipped) area,
    // since that's the only region we actually evaluated.
    double currRatio = areaOverexp / clippedBoardArea;
    double quality = 0.0;
    if (currRatio < maxAreaRatio)
        quality = std::min(1.0 - currRatio / maxAreaRatio, 1.0) * 100.0;

    return executionResult(
        quality,
        std::make_shared<OverexposureCheckDebug>(
            clippedBoardRegion,
            overexpRegion,
            clippedBoardArea,
            areaOverexp
        )
    );
}

void OverexposureCheck::validateParameters() const
{
    if (minThreshold < 0 || minThreshold > 254)
        throw std::invalid_argument("maxThreshold must be in the range (0, 254]");

    if (minThreshold >= maxThreshold)
        throw std::invalid_argument("minThreshold must be less than maxThreshold");

    if (maxAreaRatio <= 0.0 || maxAreaRatio > 1.0)
		throw std::invalid_argument("maxAreaRatio must be in the range (0.0, 1.0]");

    if (minVisibleAreaRatio <= 0.0 || minVisibleAreaRatio > 1.0)
		throw std::invalid_argument("minVisibleAreaRatio must be in the range (0.0, 1.0]");
}

std::string OverexposureCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Board check failed";
    case EvaluationSeverity::CRITICAL:
        return "Board is overexposed";
    case EvaluationSeverity::WARNING:
        return "Board is slightly overexposed";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}