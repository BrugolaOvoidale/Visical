#include "PoseDiversityCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "PoseDiversityCheckCore.hpp"


const std::string PoseDiversityCheckRegistry::CATEGORY{ "pose_diversity_params" };

PoseDiversityCheckRegistry::PoseDiversityCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void PoseDiversityCheckRegistry::registerAllParameters()
{
	// Minimum tilt
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"min_tilt",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			PoseDiversityCheckCore::Parameters::Defaults::minTilt,
			0.01,
			std::nullopt,
			0.01,
			"Minimum tilt",
			"°",
			"Sets the minimum board tilt angle in degrees required for a valid pose. "
			"Views below this threshold are avoided due to PnP tilt ambiguity and flips. "
			"Higher values require more angled views, while lower values allow poses "
			"closer to front-facing."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Maximum tilt
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"max_tilt",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			PoseDiversityCheckCore::Parameters::Defaults::maxTilt,
			0.01,
			std::nullopt,
			0.01,
			"Maximum tilt",
			"°",
			"Sets the maximum board tilt angle in degrees allowed for reliable pose "
			"evaluation. "
			"Views above this threshold are penalized or excluded because strong "
			"foreshortening degrades corner detection accuracy. "
			"Lower values keep views closer to frontal, while higher values accept "
			"steeper angles."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Minimum usable observations
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_usable_obs",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			PoseDiversityCheckCore::Parameters::Defaults::minTilt,
			1,
			std::nullopt,
			1,
			"Minimum usable observations",
			std::nullopt,
			"Sets the minimum number of usable board observations needed before "
			"computing angular spread and diversity metrics. "
			"Fewer samples make covariance estimates unreliable. "
			"Higher values require more data before scoring, while lower values allow "
			"evaluation on smaller capture sets."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Target spread
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"target_spread",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			PoseDiversityCheckCore::Parameters::Defaults::targetSpread,
			0.01,
			std::nullopt,
			0.01,
			"Target spread",
			std::nullopt,
			"Sets the target standard deviation of the board normal vector, in "
			"radians, along the weaker principal axis needed to earn a full diversity "
			"score. "
			"Lower values reach full score with narrower angular variation, while "
			"higher values require wider multi-angle coverage across both principal "
			"axes."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
