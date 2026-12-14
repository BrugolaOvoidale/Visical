#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for marks contrast check plugins.
 */
class CoVisibilityCheckTranslator : public ParameterToPluginTranslator
{
public:
	CoVisibilityCheckTranslator() = default;

	~CoVisibilityCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};