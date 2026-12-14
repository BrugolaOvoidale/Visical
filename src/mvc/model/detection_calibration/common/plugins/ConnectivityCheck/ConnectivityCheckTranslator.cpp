#include "ConnectivityCheckTranslator.hpp"
#include <unordered_map>
#include <parameter/ParameterInfo.hpp>
#include <evaluator/IPlugin.hpp>
#include "ConnectivityCheckCore.hpp"


void ConnectivityCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters
)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<ConnectivityCheckCore::Parameters> connectivityPlugin = std::dynamic_pointer_cast<ConnectivityCheckCore::Parameters>(plugin);
	if (!connectivityPlugin)
		throw std::invalid_argument("plugin is not of type ConnectivityCheckCore::Parameters");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


    // Minimum shared frame sets
    {
        auto it = parameterMap.find("min_shared_frame_sets");
        if (it != parameterMap.end())
        {
            int newValue = it->second->getValue<int>();
            if (newValue != connectivityPlugin->minSharedFrameSets)
            {
                connectivityPlugin->minSharedFrameSets = newValue;
            }
        }
    }

    // Target shared frame sets
    {
        auto it = parameterMap.find("target_shared_frame_sets");
        if (it != parameterMap.end())
        {
            int newValue = it->second->getValue<int>();
            if (newValue != connectivityPlugin->targetSharedFrameSets)
            {
                connectivityPlugin->targetSharedFrameSets = newValue;
            }
        }
    }
}
