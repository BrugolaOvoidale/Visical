#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing multi-camera calibration parameters.
 */
class MultiCameraCalibrationParametersRegistry : public ParameterRegistry
{
public:
    /** @brief Root category name. */
    static const std::string CATEGORY;

	MultiCameraCalibrationParametersRegistry();

	~MultiCameraCalibrationParametersRegistry() = default;

private:
	void registerAllParameters();
};