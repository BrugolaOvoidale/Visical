#include "PoseDiversityCheckTranslator.hpp"
#include <unordered_map>
#include <parameter/ParameterInfo.hpp>
#include <evaluator/IPlugin.hpp>
#include "PoseDiversityCheckCore.hpp"


void PoseDiversityCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters
)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<PoseDiversityCheckCore::Parameters> poseDiversityPlugin = std::dynamic_pointer_cast<PoseDiversityCheckCore::Parameters>(plugin);
	if (!poseDiversityPlugin)
		throw std::invalid_argument("plugin is not of type PoseDiversityCheckCore::Parameters");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;

    // Minimum tilt
    {
        auto it = parameterMap.find("min_tilt");
        if (it != parameterMap.end())
        {
            double newValue = it->second->getValue<double>();
            if (newValue != poseDiversityPlugin->minTilt)
            {
                poseDiversityPlugin->minTilt = newValue;
            }
        }
    }

    // Maximum tilt
    {
        auto it = parameterMap.find("max_tilt");
        if (it != parameterMap.end())
        {
            double newValue = it->second->getValue<double>();
            if (newValue != poseDiversityPlugin->maxTilt)
            {
                poseDiversityPlugin->maxTilt = newValue;
            }
        }
    }

    // Minimum usable observations
    {
        auto it = parameterMap.find("min_usable_obs");
        if (it != parameterMap.end())
        {
            int newValue = it->second->getValue<int>();
            if (newValue != poseDiversityPlugin->minUsableObs)
            {
                poseDiversityPlugin->minUsableObs = newValue;
            }
        }
    }

    // Target spread
    {
        auto it = parameterMap.find("target_spread");
        if (it != parameterMap.end())
        {
            double newValue = it->second->getValue<double>();
            if (newValue != poseDiversityPlugin->targetSpread)
            {
                poseDiversityPlugin->targetSpread = newValue;
            }
        }
    }
}
