#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing RMS reprojection error validation parameters.
 */
class RigRMSErrorCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	RigRMSErrorCheckRegistry();

	~RigRMSErrorCheckRegistry() = default;

private:
	void registerAllParameters();
};