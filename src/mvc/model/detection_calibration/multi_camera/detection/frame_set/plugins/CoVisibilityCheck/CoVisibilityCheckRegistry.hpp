#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing (FOV) coverage validation parameters.
 */
class CoVisibilityCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	CoVisibilityCheckRegistry();

	~CoVisibilityCheckRegistry() = default;

private:
	void registerAllParameters();
};