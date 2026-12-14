#include "RigFOVCoverageCheckCore.hpp"
#include <opencv2/calib3d.hpp>


constexpr size_t kGridW = 32;
constexpr size_t kGridH = 24;
constexpr size_t kDepthSamples = 8;
constexpr size_t kMaxPoseSamples = 200;     // cap for the O(n^2) medoid

static double rotationAngle(const cv::Matx33d& R)
{
    const double c = std::clamp((cv::trace(R) - 1.0) * 0.5, -1.0, 1.0);
    return std::acos(c);
}

// Returns the image border of `cam` expressed in normalized (undistorted) coordinates.
// This contour is the true FOV boundary and is never evaluated outside the calibrated domain.
static std::vector<cv::Point2f> fovContourNormalized(
    const CalibratedCamera& cam,
    int samplesPerSide = 64)
{
    const float W = static_cast<float>(cam.imageSize().width);
    const float H = static_cast<float>(cam.imageSize().height);

    std::vector<cv::Point2f> border;
    border.reserve(4 * samplesPerSide);

    // top: left → right
    for (int i = 0; i < samplesPerSide; ++i)
        border.emplace_back(W * i / samplesPerSide, 0.f);

    // right: top → bottom
    for (int i = 0; i < samplesPerSide; ++i)
        border.emplace_back(W, H * i / samplesPerSide);

    // bottom: right → left
    for (int i = 0; i < samplesPerSide; ++i)
        border.emplace_back(W * (samplesPerSide - i) / samplesPerSide, H);

    // left: bottom → top
    for (int i = 0; i < samplesPerSide; ++i)
        border.emplace_back(0.f, H * (samplesPerSide - i) / samplesPerSide);

    std::vector<cv::Point2f> contour;
    cv::undistortPoints(border, contour, cam.cameraMatrix(), cam.distortionModel().coeffs());

    return contour;
}

// Which cells of src's grid see something that also lands inside dst's image,
// for any depth in [zMin, zMax]. (R, t) maps src camera coords → dst camera coords.
static cv::Mat overlapMask(
    const CalibratedCamera& src,
    const CalibratedCamera& dst,
    const cv::Matx33d& R,
    const cv::Vec3d& t,
    double zMin,
    double zMax)
{
    // 1. Source grid centres → normalized coordinates (once)
    std::vector<cv::Point2f> centers;
    centers.reserve(kGridW * kGridH);
    for (size_t gy = 0; gy < kGridH; ++gy)
    {
        for (size_t gx = 0; gx < kGridW; ++gx)
        {
            centers.emplace_back(
                (gx + 0.5f) * src.imageSize().width / kGridW,
                (gy + 0.5f) * src.imageSize().height / kGridH);
        }
    }

    std::vector<cv::Point2f> normalizedSrc;
    cv::undistortPoints(centers, normalizedSrc,
        src.cameraMatrix(), src.distortionModel().coeffs());

    // 2. Destination FOV boundary in normalized coordinates (once)
    const std::vector<cv::Point2f> dstFov = fovContourNormalized(dst);

    cv::Mat mask = cv::Mat::zeros(kGridH, kGridW, CV_8U);

    // 3. Sample depths and test in normalized space
    for (size_t k = 0; k < kDepthSamples; ++k)
    {
        const double z = zMin * std::pow(zMax / zMin,
            k / static_cast<double>(kDepthSamples - 1));

        for (size_t i = 0; i < normalizedSrc.size(); ++i)
        {
            // Ray in source camera
            const cv::Vec3d X(normalizedSrc[i].x * z,
                normalizedSrc[i].y * z,
                z);

            // Transform into destination camera
            const cv::Vec3d Y = R * X + t;

            if (Y[2] <= 1e-6)               // behind the destination camera
                continue;

            // Normalized coordinates in destination
            const cv::Point2f n(static_cast<float>(Y[0] / Y[2]),
                static_cast<float>(Y[1] / Y[2]));

            // Inside the true (undistorted) FOV?
            if (cv::pointPolygonTest(dstFov, n, /*measureDist=*/false) >= 0)
            {
                mask.at<uchar>(static_cast<int>(i / kGridW),
                    static_cast<int>(i % kGridW)) = 255;
            }
        }
    }

    return mask;
}

// Turns the coarse grid mask (kGridH x kGridW, values 0/255) into a cv::Rect
// that FOVCoverageCheckCore::compute uses as its evaluation domain.
// Returns nullopt if nothing is left.
static std::optional<CvRegion> makeOverlapRegion(
    const cv::Mat& gridMask,
    cv::Size imageSize,
    double borderExclusionRatio)
{
    cv::Mat full;
    cv::resize(gridMask, full, imageSize, 0, 0, cv::INTER_NEAREST); // stays CV_8UC1, 0/255

    // Shrink by the same margin compute() excludes at the image border: a board cannot be
    // detected right at the edge of the other camera's view either, and the mask is only
    // an estimate. Increase if scores look pessimistic on a good dataset.
    const int border = static_cast<int>(
        std::round(std::max(imageSize.width, imageSize.height) * borderExclusionRatio)
        );

    if (border > 0)
    {
        cv::erode(
            full, full,
            cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2 * border + 1, 2 * border + 1))
        );
    }

    const cv::Rect bbox = cv::boundingRect(full); // bounding box of the non-zero pixels
    if (bbox.empty())
        return std::nullopt;

    return CvRegion(full(bbox).clone(), bbox);
}

/////////////////////////////////////////////////////////////

void RigFOVCoverageCheckCore::Parameters::validate(const Parameters& params)
{
    FOVCoverageCheckCore::Parameters::validate(params);

    if (params.depthRangeMargin <= 0)
        throw std::invalid_argument("depthRangeMargin must be greater than 0.0");

    if (params.minSharedFrameSets < kMinToBoostrapPose)
        throw std::invalid_argument("minSharedFrameSets must be greater or equal than " + std::to_string(kMinToBoostrapPose));

    if (params.minOverlapAreaRatio <= 0 || params.minOverlapAreaRatio > 1.0)
        throw std::invalid_argument("minOverlapAreaRatio must be in the range (0.0, 1.0]");
}

/////////////////////////////////////////////////////////////

RigFOVCoverageCheckCore::Result RigFOVCoverageCheckCore::compute(
    const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
    const std::unordered_map<std::string, CalibratedCamera>& cameras,
    const Parameters& params)
{
    // 1. Check input
    if (sharedObs.empty())
        throw std::invalid_argument("sharedObs is empty");

    if (cameras.empty())
        throw std::invalid_argument("cameras is empty");

    if (cameras.size() < 2)
        throw std::invalid_argument("At least 2 cameras are required");

    // 2. Build edges
    std::vector<RigFOVCoverageCheckDebug::PairCoverage> pairResults;
    double quality = std::numeric_limits<double>::max();
    
    std::set<std::string> allCams;
    for (const auto& kv : cameras) allCams.insert(kv.first);

    std::vector<MultiCameraHelpers::PairKey> requiredPairs = MultiCameraHelpers::resolveRequiredPairs(
        allCams,
        sharedObs,
        params.minSharedFrameSets
    );

    // 3. Score every REQUIRED pair (missing pairs are scored, not skipped)
    for (const auto& key : requiredPairs)
    {
        RigFOVCoverageCheckDebug::PairCoverage pc;
        pc.A.cameraId = key.first;
        pc.B.cameraId = key.second;

        const auto it = sharedObs.find(key);
        pc.sharedFrameSets = (it == sharedObs.end()) ? 0 : it->second.size();

        if (!cameras.contains(key.first) || !cameras.contains(key.second))
            pc.status = "Missing intrinsics";
        else if (pc.sharedFrameSets == 0)
            pc.status = "No shared frame-sets";
        else if (pc.sharedFrameSets < params.minSharedFrameSets)
            pc.status = "Too few shared frame-sets";
        else
        {
            pc.bootstrapped = true;

            const CalibratedCamera& camA = cameras.at(key.first);
            const CalibratedCamera& camB = cameras.at(key.second);

            // 2a. Bootstrap relative pose A->B from the shared frame-sets.
            struct Sample { cv::Matx33d R; cv::Vec3d t; };
            std::vector<Sample> samples;
            std::vector<std::vector<cv::Point2f>> ptsA, ptsB;
            double zMinA = 1e30, zMaxA = 0, zMinB = 1e30, zMaxB = 0;

            const size_t stride = std::max<size_t>(1, it->second.size() / kMaxPoseSamples);
            for (size_t i = 0; i < it->second.size(); ++i)
            {
                const MultiCameraHelpers::SharedObs& o = it->second[i];
                ptsA.push_back(o.a->imagePoints());
                ptsB.push_back(o.b->imagePoints());

                if (i % stride != 0)
                    continue;

                if (!o.a->hasPose() || !o.b->hasPose())
                    continue;

                const Pose& poseA = o.a->pose();
                const Pose& poseB = o.b->pose();

                const cv::Matx33d R = poseB.R * poseA.R.t();
                samples.push_back({ R, poseB.t - R * poseA.t });
                zMinA = std::min(zMinA, poseA.t[2]); zMaxA = std::max(zMaxA, poseA.t[2]);
                zMinB = std::min(zMinB, poseB.t[2]); zMaxB = std::max(zMaxB, poseB.t[2]);
            }

            if (samples.size() < kMinToBoostrapPose)
                pc.status = "no usable relative pose";
            else
            {
                // 2b. Medoid of the implied transforms (robust to a few bad frame-sets).
                std::vector<double> tn;
                for (const auto& s : samples) tn.push_back(cv::norm(s.t));

                std::nth_element(tn.begin(), tn.begin() + tn.size() / 2, tn.end());
                const double baseline = std::max(1e-6, tn[tn.size() / 2]);

                size_t best = 0;
                double bestCost = std::numeric_limits<double>::max();
                for (size_t i = 0; i < samples.size(); ++i)
                {
                    double cost = 0;
                    for (size_t j = 0; j < samples.size(); ++j)
                    {
                        cost += rotationAngle(samples[i].R.t() * samples[j].R) + cv::norm(samples[i].t - samples[j].t) /
                            baseline;
                    }

                    if (cost < bestCost)
                    {
                        bestCost = cost;

                        best = i;
                    }
                }

                const cv::Matx33d R = samples[best].R;
                const cv::Vec3d t = samples[best].t;

                // 2c. Overlap regions (coarse grid masks) in both images, over the observed depth range.
                const cv::Mat gridA = overlapMask(
                    camA, camB,
                    R, t,
                    zMinA / (1 + params.depthRangeMargin), zMaxA * (1 + params.depthRangeMargin)
                );
                const cv::Mat gridB = overlapMask(
                    camB, camA,
                    R.t(), -(R.t() * t),
                    zMinB / (1 + params.depthRangeMargin), zMaxB * (1 + params.depthRangeMargin)
                );

                const size_t totalCells = kGridW * kGridH;
                const int minCells = std::max(1, static_cast<int>(std::ceil(params.minOverlapAreaRatio * totalCells)));

                if (cv::countNonZero(gridA) < minCells || cv::countNonZero(gridB) < minCells)
                {
                    pc.status = "Negligible overlap region"; // score stays 0
                }
                else
                {
                    // 2d. Existing coverage metric, evaluated only inside the overlap.
                    std::optional<CvRegion> validRegionA = makeOverlapRegion(gridA, camA.imageSize(), params.borderExclusionRatio);
                    std::optional<CvRegion> validRegionB = makeOverlapRegion(gridB, camB.imageSize(), params.borderExclusionRatio);

                    if (!validRegionA || !validRegionB)
                    {
                        pc.status = "Negligible overlap region"; // score stays 0
                    }
                    else
                    {
                        try
                        {
                            FOVCoverageCheckCore::Result rA = FOVCoverageCheckCore::compute(ptsA, camA.imageSize(), params, validRegionA);
                            rA.debug.borderMask()->write("rA_borderMask.png");

                            FOVCoverageCheckCore::Result rB = FOVCoverageCheckCore::compute(ptsB, camB.imageSize(), params, validRegionB);
                            rB.debug.borderMask()->write("rB_borderMask.png");

                            pc.score = std::min(rA.score, rB.score);
                            pc.status = "ok";
                            pc.A.coverage = std::move(rA);
                            pc.B.coverage = std::move(rB);
                        }
                        catch (const std::exception& ex)
                        {
                            pc.status = ex.what();
                        }
                    }
                }
            }
        }

        quality = std::min(quality, pc.score);
        pairResults.push_back(std::move(pc));
    }

    // 4. Aggregate: weakest required pair
    if (pairResults.empty())
        quality = 0.0;

    return RigFOVCoverageCheckCore::Result(
        quality,
        RigFOVCoverageCheckDebug(std::move(pairResults))
    );
}
