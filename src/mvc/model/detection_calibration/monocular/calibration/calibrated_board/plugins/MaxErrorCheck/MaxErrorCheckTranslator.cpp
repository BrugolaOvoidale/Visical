#include "MaxErrorCheckTranslator.hpp"
#include <unordered_map>
#include <stdexcept>
#include <parameter/ParameterInfo.hpp>
#include "MaxErrorCheck.hpp"


void MaxErrorCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<MaxErrorCheck> reprojErrorPlugin = std::dynamic_pointer_cast<MaxErrorCheck>(plugin);
	if (!reprojErrorPlugin)
		throw std::invalid_argument("plugin is not of type MaxErrorCheck");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


	// Excellent max error
	{
		auto it = parameterMap.find("excellent_max_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->excellentMaxError)
			{
				reprojErrorPlugin->excellentMaxError = newValue;
			}
		}
	}

	// Max max error
	{
		auto it = parameterMap.find("max_max_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->maxMaxError)
			{
				reprojErrorPlugin->maxMaxError = newValue;
			}
		}
	}
}
