#include "BoardGeometryConfiguration.hpp"
#include <calibration/detector/ChessboardParameters.hpp>
#include <calibration/detector/CircleboardParameters.hpp>
#include <calibration/detector/ArucoParameters.hpp>
#include <calibration/detector/CharucoParameters.hpp>
#include <calibration/detector/AprilTagParameters.hpp>


BoardGeometryConfiguration::BoardGeometryConfiguration(
    BoardPattern pattern,
    std::shared_ptr<PatternParameters::Geometry> geometry)
{
    if (!geometry)
        throw std::invalid_argument("geometry is nullptr");

    switch (pattern)
    {
        case BoardPattern::CHESSBOARD:
            geometry_ = std::make_shared<ChessboardParameters::Geometry>(
                std::move(*std::static_pointer_cast<ChessboardParameters::Geometry>(geometry))
            );

            break;

        case BoardPattern::SYMMETRIC_CIRCLES:
        case BoardPattern::ASYMMETRIC_CIRCLES:
            geometry_ = std::make_shared<CircleboardParameters::Geometry>(
                std::move(*std::static_pointer_cast<CircleboardParameters::Geometry>(geometry))
            );

            break;

        case BoardPattern::ARUCO:
            geometry_ = std::make_shared<ArucoParameters::Geometry>(
                std::move(*std::static_pointer_cast<ArucoParameters::Geometry>(geometry))
            );

            break;

        case BoardPattern::CHARUCO:
            geometry_ = std::make_shared<CharucoParameters::Geometry>(
                std::move(*std::static_pointer_cast<CharucoParameters::Geometry>(geometry))
            );

            break;

        case BoardPattern::APRIL_TAG:
            geometry_ = std::make_shared<AprilTagParameters::Geometry>(
                std::move(*std::static_pointer_cast<AprilTagParameters::Geometry>(geometry))
            );

            break;

        default:
            throw std::invalid_argument("pattern type not supported");
    }

    pattern_ = pattern;
}

//////////////////////////////////////////////////////////

BoardPattern BoardGeometryConfiguration::pattern() const
{
    return pattern_;
}

const std::shared_ptr<PatternParameters::Geometry>& BoardGeometryConfiguration::geometry() const
{
    return geometry_;
}