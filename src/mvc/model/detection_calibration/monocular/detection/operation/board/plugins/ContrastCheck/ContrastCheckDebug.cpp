#include "ContrastCheckDebug.hpp"


ContrastCheckDebug::ContrastCheckDebug(
	std::vector<std::vector<CvContour>> dilatedMarks,
	double contrast,
	std::vector<Mark> marks)
	: dilatedMarks_(std::move(dilatedMarks)),
	contrast_(contrast),
	marks_(std::move(marks))
{
}

////////////////////////////////////////////////////

const std::vector<std::vector<CvContour>>& ContrastCheckDebug::dilatedMarks() const
{
	return dilatedMarks_;
}

double ContrastCheckDebug::contrast() const
{
	return contrast_;
}

const std::vector<ContrastCheckDebug::Mark>& ContrastCheckDebug::marks() const
{
	return marks_;
}