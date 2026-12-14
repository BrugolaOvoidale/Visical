#include "CoVisibilityCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "CoVisibilityCheck.hpp"


const std::string CoVisibilityCheckRegistry::CATEGORY{ CoVisibilityCheck::ID };

CoVisibilityCheckRegistry::CoVisibilityCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void CoVisibilityCheckRegistry::registerAllParameters()
{
	// Minimum cameras
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_cameras",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			CoVisibilityCheck::Defaults::minCameras,
			1,
			std::nullopt,
			1,
			"Minimum cameras",
			std::nullopt,
			"Sets the lower bound of number of cameras considered for co-visibility evaluation. "
			"Values below this threshold are treated as insufficient co-visibility and will "
			"produce a low score. Lowering this value makes the plugin more tolerant of low "
			"co-visibility boards, while increasing it makes the plugin stricter, requiring "
			"more cameras to see the board to achieve a high quality score."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
