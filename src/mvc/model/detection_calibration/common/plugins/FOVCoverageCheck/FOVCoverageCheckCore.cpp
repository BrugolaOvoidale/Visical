#include "FOVCoverageCheckCore.hpp"
#include <numeric>
#include <cv/CvRegion.hpp>


void FOVCoverageCheckCore::Parameters::validate(const Parameters& params)
{
    if (params.borderExclusionRatio < 0.0)
        throw std::runtime_error("borderExclusionRatio must be greater or equal than 0");

    if (params.coverageNormalizationFactor <= 0.0)
        throw std::runtime_error("coverageNormalizationFactor must be greater than 0");

    if (params.minCoverageThreshold <= 0.0)
        throw std::runtime_error("minCoverageThreshold must be greater than 0");

    if (params.maxCoverageThreshold <= 0.0)
        throw std::runtime_error("maxCoverageThreshold must be greater than 0");

    if (params.minCoverageThreshold >= params.maxCoverageThreshold)
        throw std::runtime_error("minCoverageThreshold must be lower than maxCoverageThreshold");
}


/////////////////////////////////////////////////////////////


FOVCoverageCheckCore::Result FOVCoverageCheckCore::compute(
    const std::vector<std::vector<cv::Point2f>>& points,
    const cv::Size& domainSize,
    const Parameters& params,
    const std::optional<CvRegion>& validRegion)
{
    if (points.empty())
        throw std::invalid_argument("points is empty");

    if (domainSize.width <= 0 || domainSize.height <= 0)
        throw std::invalid_argument("Invalid domainSize size");


    CvRegion pointsRegion = CvRegion::fromPoints(points);

    // 1) Distance transform (float image)
    CvImage distanceImage = CvImage::distanceTransform(pointsRegion, domainSize.width, domainSize.height);

    // 2) Create border mask to exclude unreliable edges
    const double border = std::max(domainSize.width, domainSize.height) * params.borderExclusionRatio;
    const int r1 = static_cast<int>(std::round(border));
    const int c1 = static_cast<int>(std::round(border));
    const int r2 = domainSize.height - 1 - r1;
    const int c2 = domainSize.width - 1 - c1;

    if (r2 <= r1 || c2 <= c1)
        throw std::runtime_error("Image too small for border exclusion");

    CvRegion borderMask = CvRegion::fromRectangle(r1, c1, r2, c2);

    // Rectangle used as the reference scale for the score.
    // The whole domain.
    cv::Rect referenceRect(0, 0, domainSize.width, domainSize.height);

    // The bounding box of the area to actually evaluate (overlap [intersection] border-excluded image).
    if (validRegion.has_value())
    {
        borderMask = borderMask & validRegion.value();

        const cv::Rect borderRect(c1, r1, c2 - c1 + 1, r2 - r1 + 1);
        referenceRect = borderRect & validRegion->boundingBox();

        if (referenceRect.empty())
            throw std::runtime_error("Evaluation region is empty");
    }

    // 3) Get maximum distance value within border mask
    std::vector<double> maxVals;
    // distanceImage is float; use cvImage::minMaxGray with mask
    distanceImage.minMaxGray(borderMask, 3, nullptr, &maxVals, nullptr);

    if (maxVals.empty())
        throw std::runtime_error("No max val found");


    double maxVal = *std::max_element(maxVals.begin(), maxVals.end());

    // 4) Reference diagonal: of the evaluated region, not of the full image
    const double referenceDiagonal = std::hypot(
        static_cast<double>(referenceRect.width - 1),
        static_cast<double>(referenceRect.height - 1)
    );

    // 5) Compute Ratio and score exactly
    double ratio = 0.0;
    if (referenceDiagonal > 0.0)
        ratio = (maxVal / referenceDiagonal) * params.coverageNormalizationFactor;

    double tmp1 = 1.0 - ratio;
    double tmp2 = (tmp1 - params.minCoverageThreshold) / (params.maxCoverageThreshold - params.minCoverageThreshold);
    double quality = std::clamp(tmp2, 0.0, 1.0) * 100.0;

    // 6) Return result using same thresholds
    return Result(
        quality,
        FOVCoverageCheckDebug(distanceImage, std::move(borderMask))
    );
}

