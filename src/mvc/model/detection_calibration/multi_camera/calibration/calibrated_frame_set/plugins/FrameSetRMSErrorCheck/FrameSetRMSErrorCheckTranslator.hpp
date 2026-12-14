#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for frame-set RMS error check plugins.
 */
class FrameSetRMSErrorCheckTranslator : public ParameterToPluginTranslator
{
public:
	FrameSetRMSErrorCheckTranslator() = default;

	~FrameSetRMSErrorCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};