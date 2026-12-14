#include "MultiCameraCalibrator.hpp"
#include <set>
#include <queue>
#include <ceres/ceres.h>
#include <calibration/Board.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include "ReprojectionCost.hpp"


// Applies OpenCV's tilted-sensor perspective correction to already
// radial/tangential/thin-prism-distorted normalized coordinates (xd, yd).
// Reduces exactly to the identity map when tauX == tauY == 0.
static void applyTiltedSensor(
    double xd, double yd,
    double tauX, double tauY,
    double& xOut, double& yOut)
{
    if (tauX == 0.0 && tauY == 0.0)
    {
        xOut = xd;
        yOut = yd;

        return;
    }

    const double cosX = std::cos(tauX), sinX = std::sin(tauX);
    const double cosY = std::cos(tauY), sinY = std::sin(tauY);

    // R = Ry(tauY) * Rx(tauX)
    const double R00 = cosY, R01 = sinY * sinX, R02 = sinY * cosX;
    const double R10 = 0.0, R11 = cosX, R12 = -sinX;
    const double R20 = -sinY, R21 = cosY * sinX, R22 = cosY * cosX;

    const double u = double(R00) * xd + double(R01) * yd + double(R02);
    const double v = double(R10) * xd + double(R11) * yd + double(R12);
    const double w = double(R20) * xd + double(R21) * yd + double(R22);

    xOut = u / w;
    yOut = v / w;
}

static cv::Vec4d meanQuat(const std::vector<cv::Vec4d>& qs)
{
    cv::Vec4d sum(0, 0, 0, 0);

    for (auto& q : qs) sum += q;

    double n = cv::norm(sum);

    return n > 1e-12 ? sum * (1.0 / n) : cv::Vec4d(1, 0, 0, 0);
}

static cv::Vec3d medianVec3(std::vector<cv::Vec3d> v)
{
    size_t n = v.size();

    std::vector<double> xs(n), ys(n), zs(n);

    for (size_t i = 0; i < n; ++i) { xs[i] = v[i][0]; ys[i] = v[i][1]; zs[i] = v[i][2]; }

    std::sort(xs.begin(), xs.end());
    std::sort(ys.begin(), ys.end());
    std::sort(zs.begin(), zs.end());

    return cv::Vec3d(xs[n / 2], ys[n / 2], zs[n / 2]);
}

// Averages a set of relative poses (same camA->camB transform,
// sampled independently per shared frame) using hemisphere-consistent
// quaternion averaging plus one round of deviation-based outlier rejection.
// This only needs to be a good initializer, the subsequent bundle
// adjustment refines it against the actual reprojection error.
static Pose averagePoses(const std::vector<Pose>& samples)
{
    std::vector<cv::Vec4d> quats;
    std::vector<cv::Vec3d> trans;
    quats.reserve(samples.size());
    trans.reserve(samples.size());

    for (const auto& p : samples)
    {
        cv::Vec3d aa = p.rvec();

        double angle = cv::norm(aa);

        cv::Vec3d axis = angle > 1e-12 ? aa * (1.0 / angle) : cv::Vec3d(0, 0, 1);

        double half = angle * 0.5;

        cv::Vec4d q(
            std::cos(half),
            axis[0] * std::sin(half),
            axis[1] * std::sin(half),
            axis[2] * std::sin(half)
        );

        quats.push_back(q);
        trans.push_back(p.t);
    }

    for (size_t i = 1; i < quats.size(); ++i)
    {
        if (quats[i].dot(quats[0]) < 0) quats[i] = -quats[i];
    }


    cv::Vec4d q0 = meanQuat(quats);
    cv::Vec3d t0 = medianVec3(trans);

    std::vector<cv::Vec4d> qsIn;
    std::vector<cv::Vec3d> tsIn;
    for (size_t i = 0; i < quats.size(); ++i)
    {
        double angDot = std::min(1.0, std::abs(quats[i].dot(q0)));
        double angErrDeg = 2.0 * std::acos(angDot) * 180.0 / CV_PI;

        double transErr = cv::norm(trans[i] - t0);
        double transScale = std::max(1e-6, cv::norm(t0));

        if (angErrDeg < 10.0 && transErr < 0.25 * transScale + 1e-3)
        {
            qsIn.push_back(quats[i]);
            tsIn.push_back(trans[i]);
        }
    }

    if (qsIn.empty()) { qsIn = quats; tsIn = trans; }

    cv::Vec4d qf = meanQuat(qsIn);
    cv::Vec3d tf = medianVec3(tsIn);

    Pose result;
    double w = qf[0], x = qf[1], y = qf[2], z = qf[3];

    result.R = cv::Matx33d(
        1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w),
        2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w),
        2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)
    );

    result.t = tf;

    return result;
}

//////////////////////////////////////////////////////

MultiCameraCalibrator::MultiCameraCalibrator(
    std::map<CameraId, CalibratedCamera> rig,
    MultiCameraCalibrationParameters calibParams)
{
    validateParameters(rig, calibParams);

    rig_ = std::move(rig);

    calibParams_ = std::move(calibParams);
}

//////////////////////////////////////////////////////

void MultiCameraCalibrator::validateCalibrationInput(const std::map<CameraId, std::map<FrameSetId, Board>>& boards)
{
    if (boards.empty())
    {
        throw std::invalid_argument("No boards provided");
    }

    for (const auto& [camId, boardSet] : boards)
    {
        if (boardSet.empty())
        {
            throw std::invalid_argument("Camera at index " + std::to_string(camId.get()) + " has no boards");
        }
    }
}

void MultiCameraCalibrator::validateParameters(
    const std::map<CameraId, CalibratedCamera>& rig,
    const MultiCameraCalibrationParameters& calibParams)
{
    // Validate presence of the reference camera
    if (!rig.contains(CameraId(calibParams.referenceCamera)))
    {
        throw std::logic_error(
            "rig does not contain reference camera " + std::to_string(calibParams.referenceCamera)
        );
    }
}

void MultiCameraCalibrator::setRig(std::map<CameraId, CalibratedCamera> rig)
{
    rig_ = std::move(rig);
}

void MultiCameraCalibrator::setCalibrationParameters(MultiCameraCalibrationParameters calibParams)
{
    calibParams_ = std::move(calibParams);
}

CalibratedRig MultiCameraCalibrator::calibrate(const std::map<CameraId, std::map<FrameSetId, Board>>& boards) const
{
    validateCalibrationInput(boards);

    validateParameters(rig_, calibParams_);


    std::set<FrameSetId> droppedFrames;
    std::map<CameraId, std::map<FrameSetId, Pose>> perViewPoses = solvePerViewPnP(boards, droppedFrames);
    if (perViewPoses.empty())
    {
        throw std::runtime_error("No valid per-view PnP solutions; check detections and intrinsics.");
    }

    std::vector<PairEdge> edges = estimatePairwiseEdges(perViewPoses);
    if (edges.empty())
    {
        throw std::runtime_error("No camera pairs with sufficient shared views to build a pose graph.");
    }

    std::map<CameraId, Pose> cameraPosesInit;
    std::vector<CameraId> unconnectedCameras;
    if (!buildSpanningTreeInit(edges, cameraPosesInit, unconnectedCameras))
    {
        throw std::runtime_error("Failed to build spanning tree from reference camera.");
    }

    std::map<FrameSetId, Pose> boardPosesInit;
    initBoardPoses(cameraPosesInit, perViewPoses, boardPosesInit, droppedFrames);

    BundleResult bundleResult = runBundleAdjustment(cameraPosesInit, boardPosesInit, boards);

    return makeCalibratedRig(
        boards,
        std::move(bundleResult),
        droppedFrames,
        unconnectedCameras
    );
}

///////////////////////////////////////////////////

std::vector<CameraId> MultiCameraCalibrator::allCameraIds() const
{
    std::set<CameraId> s;

    for (auto& [k, _] : rig_) s.insert(k);

    return std::vector<CameraId>(s.begin(), s.end());
}

std::map<CameraId, std::map<FrameSetId, Pose>> MultiCameraCalibrator::solvePerViewPnP(
    const std::map<CameraId, std::map<FrameSetId, Board>>& boards,
    std::set<FrameSetId>& droppedFrames) const
{
    std::map<CameraId, std::map<FrameSetId, Pose>> perViewPoses;

    std::unordered_set<FrameSetId> allFrames;       // every frame set seen in the input
    std::unordered_set<FrameSetId> solvedFrames;    // frame sets with >= 1 valid pose

    for (const auto& [camId, boardSet] : boards)
    {
        // Register frames even for cameras not in the rig, so a frame set
        // that only exists for unknown cameras is reported as dropped.
        for (const auto& [frameSetId, board] : boardSet)
            allFrames.insert(frameSetId);

        if (!rig_.contains(camId))
            continue;

        const CalibratedCamera& camera = rig_.at(camId);

        for (const auto& [frameSetId, board] : boardSet)
        {
            const std::vector<cv::Point3f>& objectPoints = board.objectPoints();
            const std::vector<cv::Point2f>& imagePoints = board.imagePoints();

            if (static_cast<int>(objectPoints.size()) < calibParams_.minCornersForPnP)
            {
                continue;
            }

            Pose pose;
            cv::Vec3d rvec;

            bool ok = false;
            if (calibParams_.useRansacPnP)
            {
                std::vector<int> inliers;

                ok = cv::solvePnPRansac(
                    objectPoints,
                    imagePoints,
                    camera.cameraMatrix(),
                    camera.distortionModel().coeffs(),
                    rvec, pose.t, false, 100, 3.0f, 0.99, inliers, cv::SOLVEPNP_ITERATIVE
                );

                if (ok && inliers.size() < objectPoints.size() / 2) ok = false;
            }
            else
            {
                ok = cv::solvePnP(
                    objectPoints,
                    imagePoints,
                    camera.cameraMatrix(),
                    camera.distortionModel().coeffs(),
                    rvec, pose.t, false, cv::SOLVEPNP_ITERATIVE
                );
            }

            if (!ok)
            {
                continue;
            }

            cv::Rodrigues(rvec, pose.R);

            std::vector<cv::Point2f> proj;
            cv::projectPoints(
                objectPoints,
                rvec, pose.t,
                camera.cameraMatrix(),
                camera.distortionModel().coeffs(),
                proj
            );

            double sumSq = 0.0;

            for (size_t i = 0; i < proj.size(); ++i)
            {
                double dx = proj[i].x - imagePoints[i].x;
                double dy = proj[i].y - imagePoints[i].y;
                sumSq += dx * dx + dy * dy;
            }

            double rms = std::sqrt(sumSq / proj.size());

            if (rms > calibParams_.maxPnPReprojError)
            {
                continue;
            }

            perViewPoses[camId][frameSetId] = std::move(pose);
            solvedFrames.insert(frameSetId);
        }
    }

    // A frame set is dropped only if every camera failed on it.
    droppedFrames.clear();
    for (const auto& fid : allFrames)
    {
        if (!solvedFrames.contains(fid))
            droppedFrames.insert(fid);
    }

    return perViewPoses;
}

std::vector<MultiCameraCalibrator::PairEdge> MultiCameraCalibrator::estimatePairwiseEdges(const std::map<CameraId, std::map<FrameSetId, Pose>>& perViewPoses) const
{
    // frameIdx -> camId -> cam_from_board
    std::map<FrameSetId, std::map<CameraId, Pose>> byFrame;
    for (const auto& [camId, poseSet] : perViewPoses)
    {
        for (const auto& [frameSetId, pose] : poseSet)
        {
            byFrame[frameSetId][camId] = pose;
        }
    }

    std::map<std::pair<CameraId, CameraId>, std::vector<Pose>> samples;
    for (const auto& fkv : byFrame)
    {
        const auto& camMap = fkv.second;
        for (auto itA = camMap.begin(); itA != camMap.end(); ++itA)
        {
            auto itB = itA;
            ++itB;

            for (; itB != camMap.end(); ++itB)
            {
                CameraId a = itA->first, b = itB->first;

                Pose T_b_from_a = itB->second * itA->second.inverse();

                samples[{a, b}].push_back(T_b_from_a);
            }
        }
    }

    std::vector<PairEdge> edges;
    for (auto& kv : samples)
    {
        if (static_cast<int>(kv.second.size()) < calibParams_.minSharedFramesForEdge)
            continue;

        PairEdge e;
        e.camA = kv.first.first;
        e.camB = kv.first.second;
        e.T_B_from_A = averagePoses(kv.second);
        e.numSamples = static_cast<int>(kv.second.size());

        edges.push_back(e);
    }

    return edges;
}

bool MultiCameraCalibrator::buildSpanningTreeInit(
    const std::vector<PairEdge>& edges,
    std::map<CameraId, Pose>& cameraPosesInit,
    std::vector<CameraId>& unconnected) const
{
    cameraPosesInit.clear();
    unconnected.clear();

    CameraId refCamId(calibParams_.referenceCamera);

    std::vector<CameraId> cams = allCameraIds();
    if (std::find(cams.begin(), cams.end(), refCamId) == cams.end())
    {
        return false;
    }

    // Kruskal MST maximizing shared-frame count (most-observed pairs are trusted most).
    std::vector<PairEdge> sorted = edges;
    std::sort(
        sorted.begin(), sorted.end(),
        [](const PairEdge& a, const PairEdge& b) { return a.numSamples > b.numSamples; }
    );

    std::map<CameraId, CameraId> parent;
    for (CameraId c : cams) parent.emplace(c, c);

    auto find = [&](CameraId x)
        {
            while (true)
            {
                CameraId& p = parent.at(x);
                if (p == x) return x;
                p = parent.at(p);   // path halving
                x = p;
            }
        };

    std::multimap<CameraId, std::pair<CameraId, PairEdge>> adjacency;
    for (const auto& e : sorted)
    {
        CameraId ra = find(e.camA), rb = find(e.camB);
        if (ra != rb)
        {
            parent.insert_or_assign(ra, rb);
            adjacency.insert({ e.camA, {e.camB, e} });
            adjacency.insert({ e.camB, {e.camA, e} });
        }
    }

    cameraPosesInit[refCamId] = Pose::identity();
    std::queue<CameraId> q;
    q.push(refCamId);
    std::set<CameraId> visited{ refCamId };

    while (!q.empty())
    {
        CameraId cur = q.front();
        q.pop();

        auto range = adjacency.equal_range(cur);

        for (auto it = range.first; it != range.second; ++it)
        {
            CameraId nbr = it->second.first;

            if (visited.count(nbr)) continue;

            const PairEdge& e = it->second.second;

            Pose T_cur_from_world = cameraPosesInit[cur];
            Pose T_nbr_from_cur = (e.camA == cur) ? e.T_B_from_A : e.T_B_from_A.inverse();

            cameraPosesInit[nbr] = T_nbr_from_cur * T_cur_from_world;

            visited.insert(nbr);
            q.push(nbr);
        }
    }

    for (CameraId c : cams)
    {
        if (!visited.count(c)) unconnected.push_back(c);
    }

    return true;
}

void MultiCameraCalibrator::initBoardPoses(
    const std::map<CameraId, Pose>& cameraPosesInit,
    const std::map<CameraId, std::map<FrameSetId, Pose>>& perViewPoses,
    std::map<FrameSetId, Pose>& boardPosesInit,
    std::set<FrameSetId>& droppedFrames) const
{
    boardPosesInit.clear();

    // frameIdx -> camId -> cam_from_board
    std::map<FrameSetId, std::map<CameraId, Pose>> byFrame;
    for (const auto& [camId, poseSet] : perViewPoses)
    {
        for (const auto& [frameSetId, pose] : poseSet)
        {
            byFrame[frameSetId][camId] = pose;
        }
    }

    for (const auto& [frameSetId, poses] : byFrame)
    {
        bool initialized = false;

        for (const auto& [camId, pose] : poses)
        {
            if (!cameraPosesInit.contains(camId))
                continue;

            boardPosesInit[frameSetId] = cameraPosesInit.at(camId).inverse() * pose;
            initialized = true;

            break;
        }

        if (!initialized) droppedFrames.insert(frameSetId);
    }
}

MultiCameraCalibrator::BundleResult MultiCameraCalibrator::runBundleAdjustment(
    std::map<CameraId, Pose> cameraPosesInit,
    std::map<FrameSetId, Pose> boardPosesInit,
    const std::map<CameraId, std::map<FrameSetId, Board>>& boards) const
{
    if (boardPosesInit.empty())
    {
        throw std::invalid_argument("No frames could be initialized; check pattern overlap between cameras.");
    }

    std::map<CameraId, std::array<double, 6>> camParams;
    std::map<FrameSetId, std::array<double, 6>> boardParams;
    for (auto& [k, v] : cameraPosesInit) camParams[k] = v.toParams();
    for (auto& [k, v] : boardPosesInit) boardParams[k] = v.toParams();

    ceres::Problem problem;

    for (const auto& [camId, boardSet] : boards)
    {
        for (const auto& [frameSetId, board] : boardSet)
        {
            if (!camParams.count(camId) || !boardParams.count(frameSetId)) continue;

            if (!rig_.contains(camId))
                continue;

            const CalibratedCamera& camera = rig_.at(camId);
            const std::vector<cv::Point3f>& objectPoints = board.objectPoints();
            const std::vector<cv::Point2f>& imagePoints = board.imagePoints();

            for (size_t i = 0; i < objectPoints.size(); ++i)
            {
                ceres::CostFunction* cost = ReprojectionCost::Create(
                    objectPoints[i],
                    cv::Point2d(imagePoints[i].x, imagePoints[i].y),
                    camera.cameraMatrix(),
                    camera.distortionModel()
                );

                problem.AddResidualBlock(
                    cost,
                    new ceres::HuberLoss(calibParams_.huberLossDelta),
                    camParams[camId].data(), boardParams[frameSetId].data()
                );
            }
        }
    }

    if (problem.NumResidualBlocks() == 0)
    {
        throw std::runtime_error("No valid residuals; check that detections reference valid board point Ids.");
    }

    CameraId refCamId(calibParams_.referenceCamera);

    if (camParams.count(refCamId))
    {
        problem.SetParameterBlockConstant(camParams[refCamId].data());
    }

    ceres::Solver::Options options;
    options.linear_solver_type = ceres::SPARSE_SCHUR;
    options.max_num_iterations = calibParams_.maxSolverIterations;
    options.minimizer_progress_to_stdout = calibParams_.solverVerbose;
    options.num_threads = static_cast<int>(std::max(1u, std::thread::hardware_concurrency()));

    ceres::Solver::Summary summary;
    ceres::Solve(options, &problem, &summary);

    if (!summary.IsSolutionUsable())
    {
        throw std::runtime_error(
            "Ceres solver failed to find a usable solution: " +
            std::string(calibParams_.solverVerbose ? summary.FullReport() : summary.BriefReport())
        );
    }

    std::map<CameraId, Pose> cameraPoses;
    std::map<FrameSetId, Pose> boardPoses;

    for (auto& [k, v] : camParams) cameraPoses[k] = Pose::fromParams(v.data());
    for (auto& [k, v] : boardParams) boardPoses[k] = Pose::fromParams(v.data());

    double sumSq = 0.0;
    int count = 0;
    std::map<FrameSetId, std::pair<double, int>> perSet;
    std::map<CameraId, std::pair<double, int>> perCam;
    for (const auto& [camId, boardSet] : boards)
    {
        if (!cameraPoses.contains(camId))
            continue;

        const Pose& camPose = cameraPoses.at(camId);

        if (!rig_.contains(camId))
            continue;

        const CalibratedCamera& camera = rig_.at(camId);

        const cv::Matx33d& K = camera.cameraMatrix();
        const DistortionModel& distortionModel = camera.distortionModel();

        const double k1 = distortionModel.coeffOrZero(0), k2 = distortionModel.coeffOrZero(1), p1 = distortionModel.coeffOrZero(2), p2 = distortionModel.coeffOrZero(3), k3 = distortionModel.coeffOrZero(4);
        const double k4 = distortionModel.coeffOrZero(5), k5 = distortionModel.coeffOrZero(6), k6 = distortionModel.coeffOrZero(7);
        const double s1 = distortionModel.coeffOrZero(8), s2 = distortionModel.coeffOrZero(9), s3 = distortionModel.coeffOrZero(10), s4 = distortionModel.coeffOrZero(11);
        const double tauX = distortionModel.coeffOrZero(12), tauY = distortionModel.coeffOrZero(13);

        for (const auto& [frameSetId, board] : boardSet)
        {
            if (!boardPoses.contains(frameSetId))
                continue;

            const Pose& boardPose = boardPoses.at(frameSetId);
            const std::vector<cv::Point3f>& objectPoints = board.objectPoints();
            const std::vector<cv::Point2f>& imagePoints = board.imagePoints();

            for (size_t i = 0; i < objectPoints.size(); ++i)
            {
                cv::Point3d pw = boardPose.apply(objectPoints[i]);
                cv::Point3d pc = camPose.apply(pw);

                if (pc.z <= 1e-9) continue;

                double xn = pc.x / pc.z, yn = pc.y / pc.z;
                double r2 = xn * xn + yn * yn, r4 = r2 * r2, r6 = r4 * r2;
                double radial = (1 + k1 * r2 + k2 * r4 + k3 * r6) /
                    (1 + k4 * r2 + k5 * r4 + k6 * r6);
                double xd = xn * radial + 2 * p1 * xn * yn + p2 * (r2 + 2 * xn * xn) + s1 * r2 + s2 * r4;
                double yd = yn * radial + p1 * (r2 + 2 * yn * yn) + 2 * p2 * xn * yn + s3 * r2 + s4 * r4;

                double xt, yt;
                applyTiltedSensor(xd, yd, tauX, tauY, xt, yt);
                double u = K(0, 0) * xt + K(0, 2);
                double v = K(1, 1) * yt + K(1, 2);
                double dx = u - imagePoints[i].x, dy = v - imagePoints[i].y;
                double sq = dx * dx + dy * dy;
                sumSq += sq;

                ++count;

                perSet[frameSetId].first += sq;
                perSet[frameSetId].second += 1;

                perCam[camId].first += sq;
                perCam[camId].second += 1;
            }
        }
    }

    const double rmsReprojectionErrorPx = count > 0 ? std::sqrt(sumSq / count) : -1.0;

    std::map<FrameSetId, double> perSetRmsErrorPx;
    for (auto& [k, v] : perSet)
    {
        perSetRmsErrorPx[k] = v.second > 0 ?
            std::sqrt(v.first / v.second) :
            -1.0;
    }

    std::map<CameraId, double> perCameraRmsErrorPx;
    for (auto& [k, v] : perCam)
    {
        perCameraRmsErrorPx[k] = v.second > 0 ?
            std::sqrt(v.first / v.second) :
            -1.0;
    }

    
    return BundleResult(
        std::move(cameraPoses),
        std::move(boardPoses),
        rmsReprojectionErrorPx,
        std::move(perSetRmsErrorPx),
        std::move(perCameraRmsErrorPx)
    );
}

CalibratedRig MultiCameraCalibrator::makeCalibratedRig(
    const std::map<CameraId, std::map<FrameSetId, Board>>& boards,
    BundleResult bundleResult,
    const std::set<FrameSetId>& droppedFrames,
    const std::vector<CameraId>& unconnectedCameras) const
{
    // frameIdx -> camId -> cam_from_board
    std::unordered_map<FrameSetId, std::unordered_map<CameraId, Board>> byFrame;
    for (const auto& [camId, map] : boards)
    {
        for (const auto& [frameSetId, board] : map)
        {
            byFrame.try_emplace(frameSetId).first->second
                .insert_or_assign(camId, board);
        }
    }

    std::map<FrameSetId, CalibratedFrameSet> frameSets;
    for (auto& [frameSetId, map] : byFrame)
    {
        if (droppedFrames.contains(frameSetId))
        {
            frameSets.emplace(frameSetId, CalibratedFrameSet::dropped(std::move(map)));
        }
        else
        {
            frameSets.emplace(
                frameSetId,
                CalibratedFrameSet(
                    std::move(map),
                    bundleResult.perSetRmsErrorPx.at(frameSetId),
                    std::move(bundleResult.boardPoses.at(frameSetId))
                )
            );
        }
    }

    std::map<CameraId, CalibratedRig::Camera> cameras;
    for (const auto& [camId, _] : boards)
    {
        const bool isUnconnected = std::find(unconnectedCameras.begin(), unconnectedCameras.end(), camId) != unconnectedCameras.end();
        if (isUnconnected)
        {
            cameras.emplace(camId, CalibratedRig::Camera::unconneted());
        }
        else
        {
            cameras.emplace(
                camId,
                CalibratedRig::Camera(
                    bundleResult.perCameraRmsErrorPx.at(camId),
                    std::move(bundleResult.cameraPoses.at(camId))
                )
            );
        }
    }

    return CalibratedRig(
        CameraId(calibParams_.referenceCamera),
        bundleResult.rmsReprojectionErrorPx,
        std::move(frameSets),
        std::move(cameras)
    );
}
