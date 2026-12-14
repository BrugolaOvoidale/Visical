#include "RigFOVCoverageCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "RigFOVCoverageCheckCore.hpp"


const std::string RigFOVCoverageCheckRegistry::CATEGORY_RIG{ "rig_fov_coverage_params" };

RigFOVCoverageCheckRegistry::RigFOVCoverageCheckRegistry()
	: FOVCoverageCheckRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void RigFOVCoverageCheckRegistry::registerAllParameters()
{
	// Depth range margin
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"depth_range_margin",
			CATEGORY_RIG,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			RigFOVCoverageCheckCore::Parameters::Defaults::depthRangeMargin,
			0.001,
			std::nullopt,
			0.001,
			"Depth range margin",
			std::nullopt,
			"Controls the margin used to inflate the depth range of the overlap "
			"region when evaluating field-of-view coverage across cameras. "
			"Higher values expand the overlap volume to account for depth uncertainty, "
			"while lower values keep the overlap evaluation tighter around estimated depths."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Minimum shared frame sets
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_shared_frame_sets",
			CATEGORY_RIG,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			RigFOVCoverageCheckCore::Parameters::Defaults::minSharedFrameSets,
			RigFOVCoverageCheckCore::kMinToBoostrapPose,
			std::nullopt,
			1,
			"Minimum shared frame sets",
			std::nullopt,
			"Sets the minimum number of shared observation frame sets required between "
			"cameras for a valid coverage link and pose bootstrap. "
			"Values below this threshold mean no link exists, while higher values "
			"require stronger multi-view agreement."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}


	// Minimum overlap area ratio
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"min_overlap_area_ratio",
			CATEGORY_RIG,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			RigFOVCoverageCheckCore::Parameters::Defaults::minOverlapAreaRatio,
			0.001,
			1.0,
			0.001,
			"Minimum overlap area ratio",
			std::nullopt,
			"Sets the minimum overlap area ratio required for an overlapping region "
			"to be counted rather than treated as negligible. "
			"Lower values include smaller overlap regions in the coverage score, while "
			"higher values require more substantial shared area."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
