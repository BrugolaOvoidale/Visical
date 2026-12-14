#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing rig connectivity parameters.
 */
class ConnectivityCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	ConnectivityCheckRegistry();

	~ConnectivityCheckRegistry() = default;

private:
	void registerAllParameters();
};