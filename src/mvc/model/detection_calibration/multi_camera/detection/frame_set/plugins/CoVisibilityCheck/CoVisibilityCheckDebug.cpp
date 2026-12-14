#include "CoVisibilityCheckDebug.hpp"


CoVisibilityCheckDebug::CoVisibilityCheckDebug(std::vector<std::string> coVisibilityCameras)
	: coVisibilityCameras_(std::move(coVisibilityCameras))
{
}

////////////////////////////////////////////////////

const std::vector<std::string>& CoVisibilityCheckDebug::coVisibilityCameras() const
{
	return coVisibilityCameras_;
}
