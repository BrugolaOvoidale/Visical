#include "PatternParametersBuilder.hpp"
#include <UtilityFunctions.hpp>
#include <calibration/detector/ChessboardParameters.hpp>
#include <calibration/detector/CircleboardParameters.hpp>
#include <calibration/detector/ArucoParameters.hpp>
#include <calibration/detector/CharucoParameters.hpp>
#include <calibration/detector/AprilTagParameters.hpp>
#include <calibration/detector/ChessboardParametersRegistry.hpp>
#include <calibration/detector/CircleboardParametersRegistry.hpp>
#include <calibration/detector/ArucoFamilyParametersRegistry.hpp>
#include <calibration/detector/ArucoParametersRegistry.hpp>
#include <calibration/detector/CharucoParametersRegistry.hpp>
#include <calibration/detector/AprilTagParametersRegistry.hpp>


/** Typed, always-resolving access to the parameter store. */
class ParamReader
{
public:
    explicit ParamReader(const ParameterOwner& owner) : owner_(owner) {}

    template <typename T>
    T get(const char* id, const std::string& category) const
    {
        return owner_.getParameter(id, category, true)->getValue<T>();
    }

private:
    const ParameterOwner& owner_;
};

// Reads every ArUco detector field.
// The corner-refinement method lives in a pattern-specific category, so the caller provides it.
template <typename ArucoDetector>
void readArucoDetector(
    const ParamReader& r,
    ArucoDetector& a,
    const std::string& cornerRefinementCategory)
{
    const std::string& c = ArucoFamilyParametersRegistry::CATEGORY_DETECTION();

    a.adaptiveThreshWinSizeMin = r.get<int>("adaptive_thresh_win_size_min", c);
    a.adaptiveThreshWinSizeMax = r.get<int>("adaptive_thresh_win_size_max", c);
    a.adaptiveThreshWinSizeStep = r.get<int>("adaptive_thresh_win_size_step", c);
    a.adaptiveThreshConstant = r.get<double>("adaptive_thresh_constant", c);
    a.minMarkerPerimeterRate = r.get<double>("min_marker_perimeter_rate", c);
    a.maxMarkerPerimeterRate = r.get<double>("max_marker_perimeter_rate", c);
    a.polygonalApproxAccuracyRate = r.get<double>("polygonal_approx_accuracy_rate", c);
    a.minCornerDistanceRate = r.get<double>("min_corner_distance_rate", c);
    a.minDistanceToBorder = r.get<int>("min_distance_to_border", c);
    a.minMarkerDistanceRate = r.get<double>("min_marker_distance_rate", c);
    a.minGroupDistance = r.get<double>("min_group_distance", c);
    a.cornerRefinementMethod = r.get<int>("corner_refinement_method", cornerRefinementCategory);
    a.cornerRefinementWinSize = r.get<int>("corner_refinement_win_size", c);
    a.relativeCornerRefinmentWinSize = r.get<double>("relative_corner_refinement_win_size", c);
    a.cornerRefinementMaxIterations = r.get<int>("corner_refinement_max_iterations", c);
    a.cornerRefinementMinAccuracy = r.get<double>("corner_refinement_min_accuracy", c);
    a.markerBorderBits = r.get<int>("marker_border_bits", c);
    a.perspectiveRemovePixelPerCell = r.get<int>("perspective_remove_pixel_per_cell", c);
    a.perspectiveRemoveIgnoredMarginPerCell = r.get<double>("perspective_remove_ignored_margin_per_cell", c);
    a.maxErroneousBitsInBorderRate = r.get<double>("max_erroneous_bits_in_border_rate", c);
    a.minOtsuStdDev = r.get<double>("min_otsu_std_dev", c);
    a.errorCorrectionRate = r.get<double>("error_correction_rate", c);
    a.detectInvertedMarker = r.get<bool>("detect_inverted_marker", c);
    a.useAruco3Detection = r.get<bool>("use_aruco3_detection", c);
    a.minSideLengthCanonicalImg = r.get<int>("min_side_length_canonical_img", c);
    a.minMarkerLengthRatioOriginalImg = r.get<double>("min_marker_length_ratio_original_img", c);
}

template <typename ArucoRefine>
void readArucoRefine(
    const ParamReader& r,
    ArucoRefine& a)
{
    const std::string& c = ArucoFamilyParametersRegistry::CATEGORY_REFINE();

    a.minRepDistance = r.get<double>("min_rep_distance", c);
    a.errorCorrectionRate = r.get<double>("error_correction_rate", c);
    a.checkAllOrders = r.get<bool>("check_all_orders", c);
}

template <typename ArucoDetector>
void readAprilTagDetector(
    const ParamReader& r,
    ArucoDetector& a)
{
    const std::string& c = AprilTagParametersRegistry::CATEGORY_DETECTION;

    a.aprilTagQuadDecimate = r.get<double>("april_tag_quad_decimate", c);
    a.aprilTagQuadSigma = r.get<double>("april_tag_quad_sigma", c);
    a.aprilTagMinClusterPixels = r.get<int>("april_tag_min_cluster_pixels", c);
    a.aprilTagMaxNmaxima = r.get<int>("april_tag_max_nmaxima", c);
    a.aprilTagCriticalRad = r.get<double>("april_tag_critical_rad", c);
    a.aprilTagMaxLineFitMse = r.get<double>("april_tag_max_line_fit_mse", c);
    a.aprilTagMinWhiteBlackDiff = r.get<int>("april_tag_min_white_black_diff", c);
    a.aprilTagDeglitch = r.get<int>("april_tag_deglitch", c);
}

static std::shared_ptr<PatternParameters> buildChessboard(
    const BoardGeometryConfiguration& geom,
    const ParamReader& r)
{
    ChessboardParameters::Geometry g = *std::static_pointer_cast<const ChessboardParameters::Geometry>(geom.geometry());

    const auto& det = ChessboardParametersRegistry::CATEGORY_DETECTION;
    const auto& ref = ChessboardParametersRegistry::CATEGORY_REFINE;

    ChessboardParameters::Detection d;
    d.searchAccuracy = UtilityFunctions::enumFromString<ChessboardParameters::Detection::SearchAccuracy>(
        r.get<std::string>("search_accuracy", det)).value();
    d.adaptiveThreshold = r.get<bool>("adaptive_threshold", det);
    d.normalizeImage = r.get<bool>("normalize_image", det);
    d.filterQuads = r.get<bool>("filter_quads", det);
    d.subpixelAccuracy = r.get<bool>("subpixel_accuracy", det);
    d.allowLargerBoards = r.get<bool>("allow_larger_boards", det);

    ChessboardParameters::Refine rf;
    rf.type = UtilityFunctions::enumFromString<ChessboardParameters::Refine::TermCriteriaType>(
        r.get<std::string>("term_criteria_type", ref)).value();
    rf.maxCount = r.get<int>("max_iterations", ref);
    rf.epsilon = r.get<double>("epsilon", ref);

    auto params = std::make_shared<ChessboardParameters>(std::move(g));
    params->detection = std::move(d);
    params->refine = std::move(rf);
    return params;
}

static std::shared_ptr<PatternParameters> buildCircleboard(
    const BoardGeometryConfiguration& geom,
    const ParamReader& r,
    bool asymmetric)
{
    CircleboardParameters::Geometry g = *std::static_pointer_cast<const CircleboardParameters::Geometry>(geom.geometry());

    CircleboardParameters::Detection d;
    d.useClustering = r.get<bool>("use_clustering", CircleboardParametersRegistry::CATEGORY_DETECTION);

    auto params = std::make_shared<CircleboardParameters>(std::move(g), asymmetric);
    params->detection = std::move(d);
    return params;
}

static std::shared_ptr<PatternParameters> buildAruco(
    const BoardGeometryConfiguration& geom,
    const ParamReader& r)
{
    ArucoParameters::Geometry g = *std::static_pointer_cast<const ArucoParameters::Geometry>(geom.geometry());

    ArucoParameters::Detection d;
    readArucoDetector(r, d.arucoDetector, ArucoParametersRegistry::CATEGORY_DETECTION());

    ArucoParameters::Refine rf;
    readArucoRefine(r, rf.arucoRefine);

    auto params = std::make_shared<ArucoParameters>(std::move(g));
    params->detection = std::move(d);
    params->refine = std::move(rf);
    return params;
}

static std::shared_ptr<PatternParameters> buildCharuco(
    const BoardGeometryConfiguration& geom,
    const ParamReader& r)
{
    CharucoParameters::Geometry g = *std::static_pointer_cast<const CharucoParameters::Geometry>(geom.geometry());

    CharucoParameters::Detection d;
    d.charuco.minMarkers = r.get<int>("min_markers", CharucoParametersRegistry::CATEGORY_DETECTION);
    d.charuco.tryRefineMarkers = r.get<bool>("try_refine_markers", CharucoParametersRegistry::CATEGORY_DETECTION);
    readArucoDetector(r, d.arucoDetector, ArucoParametersRegistry::CATEGORY_DETECTION());

    CharucoParameters::Refine rf;
    readArucoRefine(r, rf.arucoRefine);

    auto params = std::make_shared<CharucoParameters>(std::move(g));
    params->detection = std::move(d);
    params->refine = std::move(rf);

    return params;
}

static std::shared_ptr<PatternParameters> buildAprilTag(
    const BoardGeometryConfiguration& geom,
    const ParamReader& r)
{
    AprilTagParameters::Geometry g = *std::static_pointer_cast<const AprilTagParameters::Geometry>(geom.geometry());

    ArucoFamilyParameters::Detection d;
    readArucoDetector(r, d.arucoDetector, AprilTagParametersRegistry::CATEGORY_DETECTION);
    readAprilTagDetector(r, d.arucoDetector);

    ArucoFamilyParameters::Refine rf;
    readArucoRefine(r, rf.arucoRefine);

    auto params = std::make_shared<AprilTagParameters>(std::move(g));
    params->detection = std::move(d);
    params->refine = std::move(rf);
    return params;
}

////////////////////////////////////////////////////////////////////////////////

TaskResultP<std::shared_ptr<PatternParameters>> PatternParametersBuilder::build(
    const BoardGeometryConfiguration& geometry,
    const ParameterOwner& parameters)
{
    std::optional<std::shared_ptr<PatternParameters>> detParams;

    try
    {
        const ParamReader reader(parameters);
        const BoardPattern pattern = geometry.pattern();

        switch (pattern)
        {
            case BoardPattern::CHESSBOARD:          detParams = buildChessboard(geometry, reader); break;
            case BoardPattern::SYMMETRIC_CIRCLES:   detParams = buildCircleboard(geometry, reader, false); break;
            case BoardPattern::ASYMMETRIC_CIRCLES:  detParams = buildCircleboard(geometry, reader, true); break;
            case BoardPattern::ARUCO:               detParams = buildAruco(geometry, reader); break;
            case BoardPattern::CHARUCO:             detParams = buildCharuco(geometry, reader); break;
            case BoardPattern::APRIL_TAG:           detParams = buildAprilTag(geometry, reader); break;
            default: break;
        }

        if (!detParams.has_value())
        {
            return { std::nullopt, { "Unsupported board pattern", Log::Level::ERR } };
        }
    }
    catch (const std::exception& ex)
    {
        return { std::nullopt, { ex.what(), Log::Level::ERR } };
    }

    return detParams;
}
