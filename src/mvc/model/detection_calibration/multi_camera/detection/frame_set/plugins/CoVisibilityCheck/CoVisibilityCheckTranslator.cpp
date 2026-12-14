#include "CoVisibilityCheckTranslator.hpp"
#include <unordered_map>
#include <parameter/ParameterInfo.hpp>
#include "CoVisibilityCheck.hpp"


void CoVisibilityCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<CoVisibilityCheck> coVisibilityPlugin = std::dynamic_pointer_cast<CoVisibilityCheck>(plugin);
	if (!coVisibilityPlugin)
		throw std::invalid_argument("plugin is not of type CoVisibilityCheck");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


    // Minimum cameras
	{
		auto it = parameterMap.find("min_cameras");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<int>();
			if (newValue != coVisibilityPlugin->minCameras)
			{
				coVisibilityPlugin->minCameras = newValue;
			}
		}
	}
}
