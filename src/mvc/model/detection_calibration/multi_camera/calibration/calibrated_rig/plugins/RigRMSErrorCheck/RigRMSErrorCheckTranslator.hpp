#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for rig RMS reprojection error check plugins.
 */
class RigRMSErrorCheckTranslator : public ParameterToPluginTranslator
{
public:
	RigRMSErrorCheckTranslator() = default;

	~RigRMSErrorCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};