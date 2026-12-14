#include "IlluminationCheck.hpp"
#include <numeric>


static int effectiveKernel(
    const CvRegion& region,
    double ratio)
{
    const cv::Rect& bb = region.boundingBox();

    const int minSide = std::min(bb.width, bb.height);

    const int k = std::max(1, static_cast<int>(std::round(ratio * minSide)));

    return k;
}

/////////////////////////////////////////////////////////////

IlluminationCheck::IlluminationCheck(double threshold)
    : Plugin(
        std::string(ID),
        std::string(NAME),
        std::string(DESCRIPTION),
        {},
        threshold)
{
}

/////////////////////////////////////////////////////////////

std::shared_ptr<IlluminationCheck> IlluminationCheck::create(double threshold)
{
    struct Enabler : public IlluminationCheck
    {
        Enabler(double thr) : IlluminationCheck(thr) {}
    };

    return std::make_shared<Enabler>(threshold);
}

/////////////////////////////////////////////////////////////

std::shared_ptr<PluginResult> IlluminationCheck::executeImpl(
    const std::shared_ptr<Board>& board,
    const std::unordered_map<std::string, std::shared_ptr<PluginResult>>& producersResults) const
{
    if (!board->isDetected())
        return executionNotApplicable("Cannot evaluate a non-detected board");

    try
    {
        // Setup
        const BoardPattern boardPattern = board->patternType();
        CvImage image = board->image().toGray();
        const std::vector<CvContour>& marksContours = board->marksContours();
        const size_t nMarks = marksContours.size();

        std::vector<std::vector<CvContour>> dilatedMarks(nMarks);

        std::vector<std::optional<double>> maxVals(nMarks);

        // Tessalated grids (chessboard / charuco)
        if (boardPattern == BoardPattern::CHESSBOARD ||
            boardPattern == BoardPattern::CHARUCO || boardPattern == BoardPattern::APRIL_TAG)
        {
            struct CellMetrics {
                double maxVal;
                double meanVal;
                double centerX;
                double centerY;
                bool isLight;
            };
            std::vector<std::optional<CellMetrics>> cellsMetrics(nMarks);

            // Pass 1: Core sample all cells to gather metadata and coordinates
            for (size_t i = 0; i < nMarks; ++i)
            {
                const CvContour& singleMark = marksContours[i];

                // filled = true to get a solid core patch, eroded to stay away from edges
                CvRegion singleRegion = CvRegion::fromContours({ singleMark }, true);
                const int kernelSize = effectiveKernel(singleRegion, kernelRatio);

                CvRegion erodedSingle = singleRegion.erosionRectangle(kernelSize, kernelSize);

                dilatedMarks[i] = erodedSingle.toContours(CvRegion::ContourMode::BORDER_HOLES);

                CvImage croppedImage = image.crop(erodedSingle.boundingBox());

                std::vector<double> minVal;
                std::vector<double> maxVal;
                croppedImage.minMaxGray(erodedSingle, 3, &minVal, &maxVal, nullptr);

                // Guard: erosion or an out-of-bounds crop can degenerate a cell to zero
                // sampled pixels, in which case these come back empty.
                if (minVal.empty() || maxVal.empty())
                    continue;

                const cv::Rect& rect = erodedSingle.boundingBox();
                double cx = rect.x + rect.width / 2.0;
                double cy = rect.y + rect.height / 2.0;

                cellsMetrics[i] = CellMetrics{maxVal.front(), (minVal.front() + maxVal.front()) / 2.0, cx, cy, false };
            }

            // If every cell degenerated, there's nothing to score; bail here.
            const bool anyValue = std::any_of(
                cellsMetrics.begin(), cellsMetrics.end(),
                [](const auto& x) { return x.has_value(); }
            );

            if (!anyValue)
                return executionFailed("No cells could be sampled for contrast");

            // Pass 2: Calculate automatic dynamic threshold for classification
            double minMean = std::numeric_limits<double>::infinity();
            double maxMean = -std::numeric_limits<double>::infinity();
            for (const auto& cell : cellsMetrics)
            {
                if (!cell.has_value()) continue;

                minMean = std::min(minMean, cell->meanVal);
                maxMean = std::max(maxMean, cell->meanVal);
            }

            const double dynamicThreshold = (minMean + maxMean) / 2.0;

            for (auto& cell : cellsMetrics)
            {
                if (!cell.has_value())
                    continue;

                if (cell->meanVal >= dynamicThreshold)
                    cell->isLight = true;
            }

            // Pass 3: Map precise local illumination to maintain 1:1 contour indexing
            for (size_t i = 0; i < nMarks; ++i)
            {
                const std::optional<CellMetrics> cell = cellsMetrics[i];

                if (!cell.has_value())
                    continue;

                double illuminationVal = 0.0;
                if (cell->isLight)
                {
                    // White cells map their own internal pristine white peak
                    illuminationVal = cell->maxVal;
                }
                else
                {
                    // Black cells borrow the illumination value of their closest white neighbor
                    double minDistanceSq = std::numeric_limits<double>::max();
                    double nearestWhiteMax = 255.0;

                    for (const auto& refCell : cellsMetrics)
                    {
                        if (!refCell.has_value())
                            continue;

                        if (!refCell->isLight) continue;

                        double dx = cell->centerX - refCell->centerX;
                        double dy = cell->centerY - refCell->centerY;
                        double distanceSq = dx * dx + dy * dy;

                        if (distanceSq < minDistanceSq)
                        {
                            minDistanceSq = distanceSq;
                            nearestWhiteMax = refCell->maxVal;
                        }
                    }
                    illuminationVal = nearestWhiteMax;
                }

                maxVals[i] = illuminationVal;
            }
        }
        // Isolated patterns (circle grids)
        else if (boardPattern == BoardPattern::SYMMETRIC_CIRCLES ||
            boardPattern == BoardPattern::ASYMMETRIC_CIRCLES ||
            boardPattern == BoardPattern::ARUCO)
        {
            for (size_t i = 0; i < nMarks; ++i)
            {
                const CvContour& singleMark = marksContours[i];

                // filled = false is perfect here; creates a hollow ring to span outwards
                CvRegion singleRegion = CvRegion::fromContours({ singleMark }, true);
                const int kernelSize = effectiveKernel(singleRegion, kernelRatio);

                CvRegion dilatedSingle = boardPattern == BoardPattern::ARUCO ?
                    singleRegion.dilationRectangle(kernelSize, kernelSize) :
                    singleRegion.dilationCircle(kernelSize);

                dilatedMarks[i] = dilatedSingle.toContours(CvRegion::ContourMode::BORDER_HOLES);

                CvImage croppedImage = image.crop(dilatedSingle.boundingBox());

                std::vector<double> singleMaxVal;
                croppedImage.minMaxGray(dilatedSingle, 3, nullptr, &singleMaxVal, nullptr);

                if (!singleMaxVal.empty())
                    maxVals[i] = singleMaxVal.front();
            }
        }

        const bool anyValue = std::any_of(
            maxVals.begin(), maxVals.end(),
            [](const auto& x) { return x.has_value(); }
        );

        if (!anyValue)
            return executionFailed("No marks to evaluate illumination");

        double mean = 0.0;
        size_t validMarks = 0;
        for (const auto& v : maxVals)
        {
            if (v.has_value())
            {
                mean += v.value();

                ++validMarks;
            }
        }
        mean /= validMarks;

        std::vector<IlluminationCheckDebug::Mark> markScores;
        markScores.reserve(nMarks);

        double var = 0.0;

        for (const auto& val : maxVals)
        {
            double deviation = -1.0;
            double score = -1.0;

            if (val.has_value())
            {
                deviation = std::abs(val.value() - mean);
                double homogeneityScore = scoreOffsetFactor - (deviation / intensityDeviationScale);
                score = std::clamp(homogeneityScore, 0.0, 1.0) * 100.0;

                var += deviation * deviation;
            }

            markScores.emplace_back(score, val.value_or(-1.0), deviation, evaluateScore(score));
        }

        var /= validMarks;
        const double stdDev = std::sqrt(var);
        double homogeneityScore = scoreOffsetFactor - (stdDev / intensityDeviationScale);
        double quality = std::clamp(homogeneityScore, 0.0, 1.0) * 100.0;

        return executionResult(
            quality,
            std::make_shared<IlluminationCheckDebug>(
                std::move(dilatedMarks),
                mean,
                stdDev,
                std::move(markScores)
            )
        );
    }
    catch (const std::exception& e)
    {
        return executionFailed("Error checking illumination: " + std::string(e.what()));
    }
}

void IlluminationCheck::validateParameters() const
{
    if (kernelRatio <= 0.0 || kernelRatio >= 1.0)
    {
        throw std::invalid_argument("kernelRatio must be must be in the range (0.0, 1.0)");
    }

    if (intensityDeviationScale <= 0.0)
    {
        throw std::invalid_argument("Standard deviation normalization factor must be positive");
	}

    if (scoreOffsetFactor < 0.0)
    {
        throw std::invalid_argument("Score offset factor must be greater than 0");
	}
}

std::string IlluminationCheck::getMessageForSeverity(EvaluationSeverity severity) const
{
    switch (severity)
    {
    case EvaluationSeverity::FAILED:
        return "Illumination check failed";
    case EvaluationSeverity::CRITICAL:
        return "Illumination is inhomogeneous";
    case EvaluationSeverity::WARNING:
        return "Illumination is slightly inhomogeneous";
    case EvaluationSeverity::OK:
    default:
        return "";
    }
}
