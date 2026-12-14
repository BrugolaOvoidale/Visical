#include "AprilTagParameters.hpp"


AprilTagParameters::AprilTagParameters(
	AprilTagParameters::Geometry g)
	: ArucoFamilyParameters(BoardPattern::APRIL_TAG),
	geometry(std::move(g))
{
}

////////////////////////////////////////////////////////////////

const AprilTagParameters::Geometry& AprilTagParameters::getGeometry() const
{
	return geometry;
}


////////////////////////////////////////////////////////////////


AprilTagParameters::Geometry::Geometry(cv::aruco::GridBoard board)
	: PatternParameters::Geometry(board.getGridSize()),
	aprilTag(std::move(board))
{
}
