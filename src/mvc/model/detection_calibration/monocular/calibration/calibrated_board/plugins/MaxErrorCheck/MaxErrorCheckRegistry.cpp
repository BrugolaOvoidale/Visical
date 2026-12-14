#include "MaxErrorCheckRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>
#include "MaxErrorCheck.hpp"


const std::string MaxErrorCheckRegistry::CATEGORY{ MaxErrorCheck::ID };

MaxErrorCheckRegistry::MaxErrorCheckRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void MaxErrorCheckRegistry::registerAllParameters()
{
	// Excellent max error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"excellent_max_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MaxErrorCheck::Defaults::excellentMaxError,
			0.0,
			std::nullopt,
			0.1,
			"Excellent max error",
			std::nullopt,
			"Defines the max error level at which a board is considered fully satisfactory. "
			"Values at or below this threshold give a maximum quality score. "
			"Increasing this value allows boards with moderate error to be rated highly, "
			"whereas lowering it raises the standard, ensuring only very low-error"
			"boards reach full score, useful for demanding calibration processes."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}


	// Max max error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"max_max_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MaxErrorCheck::Defaults::maxMaxError,
			0.0,
			std::nullopt,
			0.1,
			"Max max error",
			std::nullopt,
			"Sets the lower bound of max error difference considered for evaluation. "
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
