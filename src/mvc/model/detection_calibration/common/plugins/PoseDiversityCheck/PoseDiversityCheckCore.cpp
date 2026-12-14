#include "PoseDiversityCheckCore.hpp"


struct ViewTilt
{
    cv::Vec3d normal;   // board normal in the camera frame, oriented against the line of sight
    double tilt;        // radians, angle between board normal and line of sight, [0, pi/2]
};

// Board normal and its viewing angle as seen by 'cam'.
static std::optional<ViewTilt> viewTilt(const CalibratedCamera& cam, const std::shared_ptr<Board>& board)
{
    if (!board || !board->hasPose())
        return std::nullopt;

    const std::vector<cv::Point2f> pts = board->imagePoints();
    if (pts.empty())
        return std::nullopt;

    // Line of sight through the board's image centroid (no board dimensions needed).
    cv::Point2f centroid(0.f, 0.f);
    for (const auto& p : pts)
    {
        centroid += p;
    }

    centroid *= 1.0f / static_cast<float>(pts.size());

    std::vector<cv::Point2f> normalized;
    cv::undistortPoints(
        std::vector<cv::Point2f>{ centroid }, normalized,
        cam.cameraMatrix(), cam.distortionModel().coeffs()
    );

    cv::Vec3d ray(normalized[0].x, normalized[0].y, 1.0);
    ray *= 1.0 / cv::norm(ray);

    const cv::Matx33d& R = board->pose().R;
    cv::Vec3d n(R(0, 2), R(1, 2), R(2, 2)); // board z-axis in camera coords

    double c = n.dot(ray);
    if (c < 0.0) // plane normal is sign-ambiguous: make all samples share a hemisphere
    {
        n = -n;
        c = -c;
    }

    return ViewTilt{ n, std::acos(std::min(1.0, c)) };
}

struct NormalSpread
{
    double    major = 0.0; // std-dev along the dominant principal axis
    double    minor = 0.0; // std-dev along the second axis
    cv::Vec3d majorAxis;
};

static NormalSpread normalSpread(const std::vector<cv::Vec3d>& normals)
{
    cv::Vec3d m(0, 0, 0);
    for (const auto& n : normals) m += n;
    m *= 1.0 / cv::norm(m);                       // mean direction (on the sphere)

    // Orthonormal tangent basis (u, v) perpendicular to m
    cv::Vec3d a = std::abs(m[0]) < 0.9 ? cv::Vec3d(1, 0, 0) : cv::Vec3d(0, 1, 0);
    cv::Vec3d u = a.cross(m);  u *= 1.0 / cv::norm(u);
    cv::Vec3d v = m.cross(u);

    // 2D tangent-plane coordinates, then 2x2 covariance
    cv::Matx22d C = cv::Matx22d::zeros();
    cv::Vec2d mean2(0, 0);
    std::vector<cv::Vec2d> t;
    for (const auto& n : normals) { t.emplace_back(n.dot(u), n.dot(v)); mean2 += t.back(); }
    mean2 *= 1.0 / t.size();
    for (const auto& p : t) { cv::Vec2d d = p - mean2; C += d * d.t(); }
    C *= 1.0 / t.size();

    cv::Vec2d evals;
    cv::Matx22d evecs;
    cv::eigen(C, evals, evecs);   // rows of evecs are eigenvectors, sorted by descending eigenvalue

    NormalSpread s;
    s.major = std::sqrt(std::max(0.0, evals[0]));
    s.minor = std::sqrt(std::max(0.0, evals[1]));

    cv::Vec3d axis = evecs(0, 0) * u + evecs(0, 1) * v;
    s.majorAxis = axis * (1.0 / cv::norm(axis));

    return s;
}

static double medianDeg(std::vector<double> v) // by value: nth_element reorders
{
    if (v.empty())
        return 0.0;

    std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());

    return v[v.size() / 2] * 180.0 / CV_PI;
}

/////////////////////////////////////////////////////////////

void PoseDiversityCheckCore::Parameters::validate(const Parameters& params)
{
    if (params.minTilt <= 0.0)
        throw std::runtime_error("minTilt must be greater or equal than 0");

    if (params.minTilt > params.maxTilt)
        throw std::runtime_error("minTilt must be lesser or equal than maxTilt");

    if (params.minUsableObs == 0)
        throw std::runtime_error("minUsableObs must be greater than 0");

    if (params.targetSpread < 0.0)
        throw std::runtime_error("targetSpread must be greater than 0");
}


/////////////////////////////////////////////////////////////

PoseDiversityCheckCore::Result PoseDiversityCheckCore::compute(
    const std::map<MultiCameraHelpers::PairKey, std::vector<MultiCameraHelpers::SharedObs>>& sharedObs,
    const std::unordered_map<std::string, CalibratedCamera>& cameras,
    const Parameters& params)
{
    // 1. Check input
    if (sharedObs.empty())
        throw std::invalid_argument("sharedObs is empty");

    if (cameras.empty())
        throw std::invalid_argument("camList is empty");

    if (cameras.size() < 2)
        throw std::invalid_argument("At least 2 cameras are required");

    // 2. Build edges
    std::vector<PoseDiversityCheckDebug::PairTilt> pairResults;
    double quality = std::numeric_limits<double>::max();

    std::set<std::string> allCams;
    for (const auto& kv : cameras) allCams.insert(kv.first);

    std::vector<MultiCameraHelpers::PairKey> requiredPairs = MultiCameraHelpers::resolveRequiredPairs(
        allCams,
        sharedObs
    );

    for (const auto& key : requiredPairs)
    {
        PoseDiversityCheckDebug::PairTilt pc;
        pc.A.cameraId = key.first;
        pc.B.cameraId = key.second;

        const auto it = sharedObs.find(key);
        pc.sharedFrameSets = (it == sharedObs.end()) ? 0 : it->second.size();

        if (!cameras.contains(key.first) || !cameras.contains(key.second))
            pc.status = "Missing intrinsics";
        else if (pc.sharedFrameSets == 0)
            pc.status = "No shared frame-sets";
        else
        {
            const CalibratedCamera& camA = cameras.at(key.first);
            const CalibratedCamera& camB = cameras.at(key.second);

            const double minTilt = params.minTilt * CV_PI / 180.0;
            const double maxTilt = params.maxTilt * CV_PI / 180.0;

            std::vector<cv::Vec3d> normalsA; // usable samples, expressed in A's frame
            std::vector<double> tiltsA, tiltsB;

            for (const auto& o : it->second)
            {
                const auto vA = viewTilt(camA, o.a);
                const auto vB = viewTilt(camB, o.b);
                if (!vA || !vB)
                    continue;

                tiltsA.push_back(vA->tilt);
                tiltsB.push_back(vB->tilt);

                const bool okA = vA->tilt >= minTilt && vA->tilt <= maxTilt;
                const bool okB = vB->tilt >= minTilt && vB->tilt <= maxTilt;
                if (okA && okB)
                    normalsA.push_back(vA->normal);
            }

            pc.A.medianTiltDeg = medianDeg(tiltsA);
            pc.B.medianTiltDeg = medianDeg(tiltsB);
            pc.usableFrameSets = normalsA.size();

            if (normalsA.size() < params.minUsableObs)
            {
                pc.status = "Too few frame-sets with usable tilt in both cameras"; // score stays 0
            }
            else
            {
                const NormalSpread s = normalSpread(normalsA);
                pc.majorSpread = s.major;
                pc.minorSpread = s.minor;
                pc.majorAxis = s.majorAxis;
                pc.score = std::clamp(s.minor / params.targetSpread, 0.0, 1.0) * 100.0;
                pc.status = "ok";
            }
        }

        quality = std::min(quality, pc.score);
        pairResults.push_back(std::move(pc));
    }

    // 3. Aggregate: weakest required pair
    if (pairResults.empty())
        quality = 0.0;

    return PoseDiversityCheckCore::Result(
        quality,
        PoseDiversityCheckDebug(std::move(pairResults))
    );
}
