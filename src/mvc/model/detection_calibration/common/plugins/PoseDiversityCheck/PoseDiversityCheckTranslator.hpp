#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for Pose diversity check plugins.
 */
class PoseDiversityCheckTranslator : public ParameterToPluginTranslator
{
public:
	PoseDiversityCheckTranslator() = default;

	~PoseDiversityCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};