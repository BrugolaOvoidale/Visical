#pragma once
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckTranslator.hpp>


/**
 * @brief Specialized translator for Rig (FOV) coverage check plugins.
 */
class RigFOVCoverageCheckTranslator : public FOVCoverageCheckTranslator
{
public:
	RigFOVCoverageCheckTranslator() = default;

	~RigFOVCoverageCheckTranslator() = default;

	void applyParametersToPlugin(
		const std::shared_ptr<IPlugin>& plugin,
		const std::vector<std::shared_ptr<ParameterInfo>>& parameters
	) override;
};