#include "RigScenePanel.hpp"
#include <wx/sizer.h>
#include <calibration/detector/Detector.hpp>


constexpr float kMmToUnits = 0.001f; // OpenGLCanvas assumes 1 unit ~ 1 meter

static const cv::Matx33d kCvToGl(1, 0, 0,
    0, -1, 0,
    0, 0, -1
);

// Helper: convert cv::Point3f / cv::Vec3d -> OpenGLCanvas::Point3D
static OpenGLCanvas::Point3D toPoint3D(float x, float y, float z)
{
    return { x * kMmToUnits, y * kMmToUnits, z * kMmToUnits };
}

static OpenGLCanvas::Point3D toPoint3D(const cv::Point3f& p)
{
    return { p.x * kMmToUnits, p.y * kMmToUnits, p.z * kMmToUnits };
}

static OpenGLCanvas::Point3D toPoint3D(const cv::Vec3d& v)
{
    return { static_cast<float>(v[0]) * kMmToUnits,
             static_cast<float>(v[1]) * kMmToUnits,
             static_cast<float>(v[2]) * kMmToUnits
    };
}

// Helper: transform a point from camera space into board space
// (board-centric rendering)
static cv::Point3f transformPoint(
    const cv::Matx33d& R,          // camera -> board rotation
    const cv::Vec3d& t,          // camera origin in board frame
    const cv::Point3f& pCam)
{
    cv::Vec3d p(pCam.x, pCam.y, pCam.z);
    cv::Vec3d res = R * p + t;

    return { static_cast<float>(res[0]),
             static_cast<float>(res[1]),
             static_cast<float>(res[2])
    };
}

// Build a classic camera frustum (5 points) in camera local coordinates
// looking down +Z.  depth is in the same units as the board.
static std::vector<cv::Point3f> makeFrustumLocal(
    const cv::Matx33d& K,
    const cv::Size& imageSize,
    float depth)
{
    const double fx = K(0, 0);
    const double fy = K(1, 1);
    const double cx = K(0, 2);
    const double cy = K(1, 2);

    const float w = static_cast<float>(imageSize.width);
    const float h = static_cast<float>(imageSize.height);

    auto corner = [&](float u, float v) -> cv::Point3f {
        float x = static_cast<float>((u - cx) / fx * depth);
        float y = static_cast<float>((v - cy) / fy * depth);
        return { x, y, depth };
        };

    std::vector<cv::Point3f> pts(5);
    pts[0] = { 0.f, 0.f, 0.f };          // optical centre
    pts[1] = corner(0.f, 0.f);
    pts[2] = corner(w, 0.f);
    pts[3] = corner(w, h);
    pts[4] = corner(0.f, h);
    return pts;
}

//////////////////////////////////////

RigScenePanel::RigScenePanel(
    wxWindow* parent,
    wxWindowID winid,
    const wxPoint& pos,
    const wxSize& size,
    long style,
    const wxString& name)
    : RenderingPanel(parent, winid, pos, size, style, name)
{
    BuildUI();
}

//////////////////////////////////////

void RigScenePanel::SetData(MultiCameraCalibrationResult calibrationData)
{
    m_calibrationData = std::move(calibrationData);

    Render();
}

void RigScenePanel::ClearData()
{
    m_calibrationData.reset();

    Render();
}

void RigScenePanel::Render()
{
    OpenGLCanvas::Scene3D scene;

    if (m_calibrationData.has_value())
        scene = BuildScene(m_calibrationData.value());

    m_openglCanvas->SetScene(std::move(scene));
}

//////////////////////////////////////

void RigScenePanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_openglCanvas = new OpenGLCanvas(this);

    vBox->Add(m_openglCanvas, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

OpenGLCanvas::Scene3D RigScenePanel::BuildScene(const MultiCameraCalibrationResult& calibrationData)
{
    OpenGLCanvas::Scene3D scene;
    
    const CalibratedRig& calibratedRig = calibrationData.rig().object();
    const std::map<CameraId, CalibratedRig::Camera>& cameras = calibratedRig.cameras();

    if (cameras.empty())
        return scene;

    const CameraId& referenceCamera = calibratedRig.referenceCamera();
    const std::map<FrameSetId, CalibratedFrameSet>& frameSets = calibratedRig.frameSets();
    const std::unordered_map<std::string, CalibratedCamera>& calibratedCameras = calibrationData.usedCameras();

    // 0. World frame == reference camera's own coordinate frame.
    {
        constexpr float axesLength = 150.0f;

        OpenGLCanvas::LineSet3D axes;
        axes.lineWidth = 3.0f;

        axes.color = { 1.0f, 0.2f, 0.2f };
        axes.segments = { { toPoint3D(0, 0, 0), toPoint3D(axesLength, 0, 0) } };
        scene.lineSets.push_back(axes);

        axes.color = { 0.2f, 1.0f, 0.2f };
        axes.segments = { { toPoint3D(0, 0, 0), toPoint3D(0, axesLength, 0) } };
        scene.lineSets.push_back(axes);

        axes.color = { 0.3f, 0.5f, 1.0f };
        axes.segments = { { toPoint3D(0, 0, 0), toPoint3D(0, 0, axesLength) } };
        scene.lineSets.push_back(axes);
    }

    // 1. Cameras (rig-centric: cameras fixed, drawn from their extrinsics),
    // now using real per-camera intrinsics where available.
    static const OpenGLCanvas::Color3 camColors[] = {
        { 0.2f, 0.8f, 1.0f },
        { 1.0f, 0.4f, 0.7f },
        { 0.4f, 1.0f, 0.5f },
        { 1.0f, 0.7f, 0.2f },
        { 0.7f, 0.4f, 1.0f },
        { 0.9f, 0.9f, 0.3f }
    };
    const size_t numColors = sizeof(camColors) / sizeof(camColors[0]);

    size_t colorIdx = 0;
    for (const auto& [camId, cam] : cameras)
    {
        if (!cam.isConnected())
            continue;

        const CalibratedCamera& currCalibCam = calibratedCameras.at(calibrationData.cameraIdToString().at(camId));

        // Resolve intrinsics for this camera
        // worldToCam: p_cam = R * p_world + t. Invert to get the camera
        // centre/orientation expressed in the world (reference-camera) frame.
        const Pose& worldToCam = cam.pose();
        cv::Matx33d R_inv = worldToCam.R.t();
        cv::Vec3d t_inv = -R_inv * worldToCam.t;

        R_inv = kCvToGl * R_inv;
        t_inv = kCvToGl * t_inv;

        std::vector<cv::Point3f> localPts = makeFrustumLocal(currCalibCam.cameraMatrix(), currCalibCam.imageSize(), 400.0f);

        std::vector<OpenGLCanvas::Point3D> worldPts;
        worldPts.reserve(localPts.size());
        for (const auto& p : localPts)
            worldPts.push_back(toPoint3D(transformPoint(R_inv, t_inv, p)));

        const bool isReference = (camId == referenceCamera);
        const OpenGLCanvas::Color3 color = isReference
            ? OpenGLCanvas::Color3{ 0.95f, 0.95f, 0.95f }
        : camColors[colorIdx % numColors];

        OpenGLCanvas::LineSet3D frustum;
        frustum.color = color;
        frustum.lineWidth = isReference ? 3.0f : 2.0f;

        for (int i = 1; i <= 4; ++i)
            frustum.segments.emplace_back(worldPts[0], worldPts[i]);

        frustum.segments.emplace_back(worldPts[1], worldPts[2]);
        frustum.segments.emplace_back(worldPts[2], worldPts[3]);
        frustum.segments.emplace_back(worldPts[3], worldPts[4]);
        frustum.segments.emplace_back(worldPts[4], worldPts[1]);

        scene.lineSets.push_back(std::move(frustum));

        OpenGLCanvas::PointSet3D centre;
        centre.color = color;
        centre.pointSize = isReference ? 12.0f : 10.0f;
        centre.points.push_back(worldPts[0]);
        scene.pointSets.push_back(std::move(centre));

        if (!isReference)
            ++colorIdx;
    }

    // 2. Board sightings: real corners + outline per frame, using the
    // board's actual geometry (shared across frames) positioned by
    // the rig's bundle-adjusted board->world pose for that frame.

    // Find one Board anywhere in the detections to source object-point
    // geometry from (pattern geometry is the same physical board every frame).
    const Board* geometrySource = nullptr;
    for (const auto& entry : calibrationData.evaluatedSets())
    {
        const std::unordered_map<CameraId, Board>& frameSet = entry.frameSet().object().frameSet();

        for (const auto& [_, board] : frameSet)
        {
            if (!board.objectPoints().empty())
            {
                geometrySource = &board;

                break;
            }
        }

        if (geometrySource)
            break;
    }

    if (geometrySource)
    {
        const std::vector<cv::Point3f>& objectPoints = geometrySource->objectPoints();
        const float boardMargin = Detector::computeBoardMargin(*geometrySource->patternGeometry());

        float baseMinX = 1e9f, baseMinY = 1e9f, baseMaxX = -1e9f, baseMaxY = -1e9f;
        for (const auto& p : objectPoints)
        {
            baseMinX = std::min(baseMinX, p.x);
            baseMaxX = std::max(baseMaxX, p.x);
            baseMinY = std::min(baseMinY, p.y);
            baseMaxY = std::max(baseMaxY, p.y);
        }
        baseMinX -= boardMargin; baseMinY -= boardMargin;
        baseMaxX += boardMargin; baseMaxY += boardMargin;

        for (const auto& [frameIdx, set] : frameSets)
        {
            if (set.isDropped())
                continue;

            // boardToWorld maps board-local points directly into the world
            // (reference-camera) frame - apply forward, do not invert.
            const Pose& boardToWorld = set.pose();
            cv::Matx33d R = kCvToGl * boardToWorld.R;
            cv::Vec3d t = kCvToGl * boardToWorld.t;

            // Corners
            OpenGLCanvas::PointSet3D pts;
            pts.color = { 1.0f, 0.85f, 0.2f };
            pts.pointSize = 4.0f;
            pts.points.reserve(objectPoints.size());
            for (const auto& p : objectPoints)
                pts.points.push_back(toPoint3D(transformPoint(R, t, p)));
            scene.pointSets.push_back(std::move(pts));

            // Outline (rectangle in board-local space, transformed to world)
            const OpenGLCanvas::Point3D c0 = toPoint3D(transformPoint(R, t, cv::Point3f(baseMinX, baseMinY, 0.0f)));
            const OpenGLCanvas::Point3D c1 = toPoint3D(transformPoint(R, t, cv::Point3f(baseMaxX, baseMinY, 0.0f)));
            const OpenGLCanvas::Point3D c2 = toPoint3D(transformPoint(R, t, cv::Point3f(baseMaxX, baseMaxY, 0.0f)));
            const OpenGLCanvas::Point3D c3 = toPoint3D(transformPoint(R, t, cv::Point3f(baseMinX, baseMaxY, 0.0f)));

            OpenGLCanvas::LineSet3D edges;
            edges.color = { 0.9f, 0.7f, 0.1f };
            edges.lineWidth = 1.5f;
            edges.segments = { { c0, c1 }, { c1, c2 }, { c2, c3 }, { c3, c0 } };
            scene.lineSets.push_back(std::move(edges));
        }
    }

    return scene;
}
