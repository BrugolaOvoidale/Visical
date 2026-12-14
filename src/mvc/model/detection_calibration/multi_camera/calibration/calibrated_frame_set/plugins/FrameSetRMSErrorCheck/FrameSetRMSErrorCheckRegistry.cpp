#include "FrameSetRMSErrorCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "FrameSetRMSErrorCheck.hpp"


const std::string FrameSetRMSErrorCheckRegistry::CATEGORY{ FrameSetRMSErrorCheck::ID };

FrameSetRMSErrorCheckRegistry::FrameSetRMSErrorCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void FrameSetRMSErrorCheckRegistry::registerAllParameters()
{
	// Excellent RMS error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"excellent_rms_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			FrameSetRMSErrorCheck::Defaults::excellentRMSError,
			0.0,
			std::nullopt,
			0.1,
			"Excellent RMS error",
			std::nullopt,
			"Defines the RMS error level at which a board is considered fully satisfactory. "
			"Values at or below this threshold give a maximum quality score. "
			"Increasing this value allows boards with moderate error to be rated highly, "
			"whereas lowering it raises the standard, ensuring only very low-error"
			"boards reach full score, useful for demanding calibration processes."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}


	// Max RMS error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"max_rms_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			FrameSetRMSErrorCheck::Defaults::maxRMSError,
			0.0,
			std::nullopt,
			0.1,
			"Max RMS error",
			std::nullopt,
			"Sets the lower bound of RMS error difference considered for evaluation. "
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
