#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing RMS reprojection error validation parameters.
 */
class CameraRMSErrorCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	CameraRMSErrorCheckRegistry();

	~CameraRMSErrorCheckRegistry() = default;

private:
	void registerAllParameters();
};