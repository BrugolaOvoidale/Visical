#include "ArucoParametersRegistry.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/numeric/ParameterNumeric.hpp>
#include <parameter/enum/ParameterEnum.hpp>
#include "ArucoFamilyParametersRegistry.hpp"
#include "ArucoParameters.hpp"


/////////////////////////////////////////////////////////////

const std::string& ArucoParametersRegistry::CATEGORY()
{
	static const std::string category{ ArucoFamilyParametersRegistry::CATEGORY() + Parameter::CATEGORY_SEP + "aruco" };

	return category;
};

const std::string& ArucoParametersRegistry::CATEGORY_GEOMETRY()
{
	static const std::string category{ CATEGORY() + Parameter::CATEGORY_SEP + "geometry"};

	return category;
};

const std::string& ArucoParametersRegistry::CATEGORY_DETECTION()
{
	static const std::string category{ CATEGORY() + Parameter::CATEGORY_SEP + "detection" };
	
	return category;
};

/////////////////////////////////////////////////////////////

ArucoParametersRegistry::ArucoParametersRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void ArucoParametersRegistry::registerAllParameters()
{
	// Dictionary
	{
		std::shared_ptr<Parameter> aParam = ParameterEnum::create(
			"dictionary",
			ArucoParametersRegistry::CATEGORY_GEOMETRY(),
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			UtilityFunctions::enumValuesToIntMap<ArucoDictionaries>(),
			cv::aruco::PredefinedDictionaryType::DICT_4X4_50,
			"Dictionary",
			std::nullopt,
			"Each dictionary indicates the number of bits and the number of markers contained."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Corner Refinement Method
	{
		std::shared_ptr<Parameter> aParam = ParameterEnum::create(
			"corner_refinement_method",
			ArucoParametersRegistry::CATEGORY_DETECTION(),
			AccessMode::READWRITE,
			VisibilityLevel::ADVANCED,
			UtilityFunctions::enumValuesToIntMap<ArucoCornerRefineMethod>(),
			ArucoParameters::Detection::Defaults::arucoDetector.cornerRefinementMethod,
			"Corner refinement method",
			std::nullopt,
			"Method used for corner refinement."
		);

		registerParameter(aParam->getParameterView());
	}
}
