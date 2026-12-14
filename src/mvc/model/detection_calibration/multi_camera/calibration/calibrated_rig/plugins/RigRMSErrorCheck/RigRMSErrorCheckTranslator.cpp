#include "RigRMSErrorCheckTranslator.hpp"
#include <unordered_map>
#include <stdexcept>
#include <parameter/ParameterInfo.hpp>
#include "RigRMSErrorCheck.hpp"


void RigRMSErrorCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<RigRMSErrorCheck> reprojErrorPlugin = std::dynamic_pointer_cast<RigRMSErrorCheck>(plugin);
	if (!reprojErrorPlugin)
		throw std::invalid_argument("plugin is not of type RigRMSErrorCheck");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


	// Excellent reprojection error
	{
		auto it = parameterMap.find("excellent_reprojection_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->excellentReprojError)
			{
				reprojErrorPlugin->excellentReprojError = newValue;
			}
		}
	}

	// Max reprojection error
	{
		auto it = parameterMap.find("max_reprojection_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->maxReprojError)
			{
				reprojErrorPlugin->maxReprojError = newValue;
			}
		}
	}
}
