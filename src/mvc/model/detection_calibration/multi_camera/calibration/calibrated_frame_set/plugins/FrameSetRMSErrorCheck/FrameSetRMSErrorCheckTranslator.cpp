#include "FrameSetRMSErrorCheckTranslator.hpp"
#include <unordered_map>
#include <stdexcept>
#include <parameter/ParameterInfo.hpp>
#include "FrameSetRMSErrorCheck.hpp"


void FrameSetRMSErrorCheckTranslator::applyParametersToPlugin(
	const std::shared_ptr<IPlugin>& plugin,
	const std::vector<std::shared_ptr<ParameterInfo>>& parameters)
{
	if (!plugin)
		throw std::invalid_argument("plugin is nullptr");

	if (parameters.empty())
		return;

	std::shared_ptr<FrameSetRMSErrorCheck> reprojErrorPlugin = std::dynamic_pointer_cast<FrameSetRMSErrorCheck>(plugin);
	if (!reprojErrorPlugin)
		throw std::invalid_argument("plugin is not of type FrameSetRMSErrorCheck");

	std::unordered_map<std::string, std::shared_ptr<ParameterInfo>> parameterMap;
	for (const auto& param : parameters) parameterMap[param->name()] = param;


	// Excellent RMS error
	{
		auto it = parameterMap.find("excellent_rms_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->excellentRMSError)
			{
				reprojErrorPlugin->excellentRMSError = newValue;
			}
		}
	}

	// Max RMS error
	{
		auto it = parameterMap.find("max_rms_error");
		if (it != parameterMap.end())
		{
			double newValue = it->second->getValue<double>();
			if (newValue != reprojErrorPlugin->maxRMSError)
			{
				reprojErrorPlugin->maxRMSError = newValue;
			}
		}
	}
}
