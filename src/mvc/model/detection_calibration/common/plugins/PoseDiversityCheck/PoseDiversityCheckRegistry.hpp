#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing pose diversity validation parameters.
 */
class PoseDiversityCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	PoseDiversityCheckRegistry();

	~PoseDiversityCheckRegistry() = default;

private:
	void registerAllParameters();
};