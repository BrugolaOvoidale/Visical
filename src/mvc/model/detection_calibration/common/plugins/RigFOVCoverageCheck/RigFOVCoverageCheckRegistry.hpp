#pragma once
#include <mvc/model/detection_calibration/common/plugins/FOVCoverageCheck/FOVCoverageCheckRegistry.hpp>


/**
 * @brief Registry for managing Rig (FOV) coverage validation parameters.
 */
class RigFOVCoverageCheckRegistry : public FOVCoverageCheckRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY_RIG;

	RigFOVCoverageCheckRegistry();

	~RigFOVCoverageCheckRegistry() = default;

private:
	void registerAllParameters();
};