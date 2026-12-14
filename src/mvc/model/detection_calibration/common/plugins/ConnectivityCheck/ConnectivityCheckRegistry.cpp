#include "ConnectivityCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "ConnectivityCheckCore.hpp"


const std::string ConnectivityCheckRegistry::CATEGORY{ "connectivity_params" };

ConnectivityCheckRegistry::ConnectivityCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void ConnectivityCheckRegistry::registerAllParameters()
{
	// Minimum shared frame sets
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_shared_frame_sets",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			ConnectivityCheckCore::Parameters::Defaults::minSharedFrameSets,
			0,
			std::nullopt,
			1,
			"Minimum shared frame sets",
			std::nullopt,
			"Sets the minimum number of shared frame sets required for a connectivity "
			"check to pass. "
			"Counts below this threshold indicate insufficient overlapping observations "
			"between cameras or views."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Target shared frame sets
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"target_shared_frame_sets",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			ConnectivityCheckCore::Parameters::Defaults::targetSharedFrameSets,
			0,
			std::nullopt,
			1,
			"Target shared frame sets",
			std::nullopt,
			"Sets the desired number of shared frame sets used to evaluate full or "
			"optimal connectivity quality. "
			"Reaching or exceeding this count indicates strong overlap across views, "
			"while values between the minimum and target represent partial coverage."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
