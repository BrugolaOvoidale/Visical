#include "CoVisibilityCheckPanel.hpp"
#include <wx/sizer.h>
#include <ImageConverter.hpp>
#include <cv/CvContour.hpp>
#include <cv/CvPainter.hpp>
#include <calibration/detector/Detector.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set/plugins/CoVisibilityCheck/CoVisibilityCheckDebug.hpp>


constexpr float kMmToUnits = 0.001f; // OpenGLCanvas assumes 1 unit ~ 1 meter

static const cv::Matx33d kCvToGl(
    1, 0, 0,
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

CoVisibilityCheckPanel::CoVisibilityCheckPanel(
	wxWindow* parent,
	wxWindowID winid,
	const wxPoint& pos,
	const wxSize& size,
	long style,
	const wxString& name)
	: RenderingPanel(parent, winid, pos, size, style, name)
{
    BuildUI();

    Render();
}

//////////////////////////////////////

void CoVisibilityCheckPanel::SetData(
    std::unordered_map<std::string, std::shared_ptr<Board>> frameSet,
    Rig rig,
    std::shared_ptr<CoVisibilityCheckDebug> debug)
{
    m_frameSet = std::move(frameSet);

    m_rig = std::make_unique<Rig>(std::move(rig));

    m_debug = std::move(debug);

	Render();
}

void CoVisibilityCheckPanel::ClearData()
{
    m_debug.reset();

    m_rig.reset();

	m_openglCanvas->ClearScene();
}

void CoVisibilityCheckPanel::Render()
{
    m_openglCanvas->SetScene(BuildScene());
}

//////////////////////////////////////

void CoVisibilityCheckPanel::BuildUI()
{
    wxBoxSizer* vBox = new wxBoxSizer(wxVERTICAL);

    m_openglCanvas = new OpenGLCanvas(this);

    vBox->Add(m_openglCanvas, 1, wxEXPAND | wxALL, 0);

    SetSizer(vBox);
}

OpenGLCanvas::Scene3D CoVisibilityCheckPanel::BuildScene() const
{
    OpenGLCanvas::Scene3D scene;

    if (!m_debug || !m_rig)
        return scene;


    const std::vector<std::string>& coVisibilityCameras = m_debug->coVisibilityCameras();
    const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = m_rig->calibratedCameras();

    if (coVisibilityCameras.empty())
        return scene;

    // 1. Board geometry (lives at the origin of the scene)
    std::shared_ptr<Board> refBoard;
    for (const auto& [_, board] : m_frameSet)
    {
        if (board && board->hasPose())
        {
            refBoard = board;

            break;
        }
    }

    if (!refBoard || !refBoard->hasPose())
        return scene;

    const std::shared_ptr<PatternParameters::Geometry>& refGeometry = refBoard->patternGeometry();
    const std::vector<cv::Point3f>& objectPoints = refBoard->objectPoints();

    // Board corners as points
    {
        OpenGLCanvas::PointSet3D pts;
        pts.color = { 1.0f, 0.85f, 0.2f };   // warm yellow
        pts.pointSize = 7.0f;
        pts.points.reserve(objectPoints.size());
        for (const auto& p : objectPoints)
            pts.points.push_back(toPoint3D(p));
        scene.pointSets.push_back(std::move(pts));
    }

    // Board outline
    {
        const float boardMargin = Detector::computeBoardMargin(*refGeometry);
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;

        for (const auto& p : objectPoints)
        {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            maxY = std::max(maxY, p.y);
        }

        minX -= boardMargin, minY -= boardMargin, maxX += boardMargin, maxY += boardMargin;

        const float z = 0.0f;

        OpenGLCanvas::LineSet3D edges;
        edges.color = { 0.9f, 0.7f, 0.1f };
        edges.lineWidth = 2.0f;
        edges.segments = {
            { toPoint3D(minX, minY, z), toPoint3D(maxX, minY, z) },
            { toPoint3D(maxX, minY, z), toPoint3D(maxX, maxY, z) },
            { toPoint3D(maxX, maxY, z), toPoint3D(minX, maxY, z) },
            { toPoint3D(minX, maxY, z), toPoint3D(minX, minY, z) }
        };
        scene.lineSets.push_back(std::move(edges));
    }

    // Board coordinate axes (X=red, Y=green, Z=blue)
    {
        float gridStep = cv::norm(objectPoints[1] - objectPoints[0]);

        // Board span in grid units
        int shorterSide = std::min(refGeometry->patternSize().width, refGeometry->patternSize().height);

        // Axes reach half the shorter board dimension
        float multiplier = static_cast<float>(shorterSide) / 2.f;
        multiplier = multiplier < 1.f ? std::ceil(multiplier) : std::floor(multiplier);

        float axesLength = gridStep * multiplier;

        OpenGLCanvas::LineSet3D axes;
        axes.lineWidth = 3.0f;

        // X - red
        axes.color = { 1.0f, 0.2f, 0.2f };
        axes.segments.push_back({ toPoint3D(0 ,0, 0), toPoint3D(axesLength, 0, 0) });
        scene.lineSets.push_back(axes);

        // Y - green
        axes.color = { 0.2f, 1.0f, 0.2f };
        axes.segments = { { toPoint3D(0, 0, 0), toPoint3D(0, axesLength, 0) } };
        scene.lineSets.push_back(axes);

        // Z - blue
        axes.color = { 0.3f, 0.5f, 1.0f };
        axes.segments = { { toPoint3D(0, 0, 0), toPoint3D(0, 0, axesLength) } };
        scene.lineSets.push_back(axes);
    }

    // 2. Cameras (board-centric: board fixed, cameras move around it)
    // 
    // A few distinct colours so the user can tell cameras apart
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
    for (const auto& co : coVisibilityCameras)
    {
        const std::shared_ptr<Board>& board = m_frameSet.at(co);
        if (!board->hasPose())
            continue;

        if (!calibratedCameras.contains(co))
            continue;

        // Pose conversion: OpenCV board->camera  ->  camera->board
        const cv::Matx33d& R = board->pose().R;
        const cv::Vec3d& t = board->pose().t;   // board -> camera

        cv::Matx33d R_inv = R.t();          // camera -> board
        cv::Vec3d t_inv = -R_inv * t;       // camera centre in board frame

        R_inv = kCvToGl * R_inv;
        t_inv = kCvToGl * t_inv;

        // Frustum in camera local space
        std::vector<cv::Point3f> localPts = makeFrustumLocal(calibratedCameras.at(co).object().cameraMatrix(), board->image().size(), 400.0f);

        // Transform to board space
        std::vector<OpenGLCanvas::Point3D> worldPts;
        worldPts.reserve(5);
        for (const auto& p : localPts)
            worldPts.push_back(toPoint3D(transformPoint(R_inv, t_inv, p)));

        // Draw the frustum as line segments
        OpenGLCanvas::LineSet3D frustum;
        frustum.color = camColors[colorIdx % numColors];
        frustum.lineWidth = 2.0f;

        // Centre -> four corners
        for (int i = 1; i <= 4; ++i)
            frustum.segments.emplace_back(worldPts[0], worldPts[i]);

        // Near-plane rectangle
        frustum.segments.emplace_back(worldPts[1], worldPts[2]);
        frustum.segments.emplace_back(worldPts[2], worldPts[3]);
        frustum.segments.emplace_back(worldPts[3], worldPts[4]);
        frustum.segments.emplace_back(worldPts[4], worldPts[1]);

        scene.lineSets.push_back(std::move(frustum));

        // Tiny point at the camera centre
        OpenGLCanvas::PointSet3D centre;
        centre.color = frustum.color;
        centre.pointSize = 10.0f;
        centre.points.push_back(worldPts[0]);
        scene.pointSets.push_back(std::move(centre));

        ++colorIdx;
    }

    return scene;
}
