#include "RigFOVCoverageCheckTranslator.hpp"
#include <unordered_map>
#include <parameter/ParameterInfo.hpp>
#include <evaluator/IPlugin.hpp>
#include "RigFOVCoverageCheckCore.hpp"


void RigFOVCoverageCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
    FOVCoverageCheckTranslator::applyParametersToPlugin(plugin, parameters);

	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<RigFOVCoverageCheckCore::Parameters> rigFovCoveragePlugin = std::dynamic_pointer_cast<RigFOVCoverageCheckCore::Parameters>(plugin);
	if (!rigFovCoveragePlugin)
		throw std::invalid_argument("plugin is not of type RigFOVCoverageCheck");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


    // Depth range margin
    {
        auto it = parameterMap.find("depth_range_margin");
        if (it != parameterMap.end())
        {
            double newValue = it->second->getValue<double>();
            if (newValue != rigFovCoveragePlugin->depthRangeMargin)
            {
                rigFovCoveragePlugin->depthRangeMargin = newValue;
            }
        }
    }

    // Minimum shared frame sets
    {
        auto it = parameterMap.find("min_shared_frame_sets");
        if (it != parameterMap.end())
        {
            int newValue = it->second->getValue<int>();
            if (newValue != rigFovCoveragePlugin->minSharedFrameSets)
            {
                rigFovCoveragePlugin->minSharedFrameSets = newValue;
            }
        }
    }

    // Minimum overlap area ratio
    {
        auto it = parameterMap.find("min_overlap_area_ratio");
        if (it != parameterMap.end())
        {
            double newValue = it->second->getValue<double>();
            if (newValue != rigFovCoveragePlugin->minOverlapAreaRatio)
            {
                rigFovCoveragePlugin->minOverlapAreaRatio = newValue;
            }
        }
    }
}
