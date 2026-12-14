#include "CameraRMSErrorCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "CameraRMSErrorCheck.hpp"


const std::string CameraRMSErrorCheckRegistry::CATEGORY{ CameraRMSErrorCheck::ID };

CameraRMSErrorCheckRegistry::CameraRMSErrorCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void CameraRMSErrorCheckRegistry::registerAllParameters()
{
	// Excellent reprojection error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"excellent_reprojection_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			CameraRMSErrorCheck::Defaults::excellentReprojError,
			0.0,
			std::nullopt,
			0.1,
			"Excellent reprojection error",
			std::nullopt,
			"Defines the reprojection error level at which a board is considered fully satisfactory. "
			"Values at or below this threshold give a maximum quality score. "
			"Increasing this value allows boards with moderate error to be rated highly, "
			"whereas lowering it raises the standard, ensuring only very low-error"
			"boards reach full score, useful for demanding calibration processes."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}


	// Max reprojection error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"max_reprojection_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			CameraRMSErrorCheck::Defaults::maxReprojError,
			0.0,
			std::nullopt,
			0.1,
			"Max reprojection error",
			std::nullopt,
			"Sets the lower bound of reprojection error difference considered for evaluation. "
			"Values above this threshold are treated as insufficient error and will produce "
			"a low score. Increasing this value makes the plugin more tolerant of high-error "
			"boards, while lowering it makes the plugin stricter, requiring less pronounced "
			"error differences to achieve a high quality score."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
