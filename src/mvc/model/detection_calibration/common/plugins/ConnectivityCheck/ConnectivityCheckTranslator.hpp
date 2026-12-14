#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for rig connectivity check plugins.
 */
class ConnectivityCheckTranslator : public ParameterToPluginTranslator
{
public:
	ConnectivityCheckTranslator() = default;

	~ConnectivityCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};