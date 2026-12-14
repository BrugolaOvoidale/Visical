#pragma once
#include <evaluator/ParameterToPluginTranslator.hpp>


/**
 * @brief Specialized translator for RMS reprojection error check plugins.
 */
class CameraRMSErrorCheckTranslator : public ParameterToPluginTranslator
{
public:
	CameraRMSErrorCheckTranslator() = default;

	~CameraRMSErrorCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};