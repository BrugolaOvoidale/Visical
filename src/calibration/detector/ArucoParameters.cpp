#include "ArucoParameters.hpp"


ArucoParameters::ArucoParameters(ArucoParameters::Geometry g)
	: ArucoFamilyParameters(BoardPattern::ARUCO),
	geometry(std::move(g))
{
}

////////////////////////////////////////////////////////////////

const ArucoParameters::Geometry& ArucoParameters::getGeometry() const
{
	return geometry;
}


////////////////////////////////////////////////////////////////


ArucoParameters::Geometry::Geometry(
	float ml,
	cv::aruco::Dictionary d)
	: PatternParameters::Geometry(cv::Size(1,1)),
	dictionary(std::move(d)),
	markerLength(ml)
{
}
