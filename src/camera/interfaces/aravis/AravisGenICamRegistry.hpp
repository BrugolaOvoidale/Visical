#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing Aravis GenICam parameters.
 */
class AravisGenICamRegistry : public ParameterRegistry
{
public:
	/** * @brief The category identifier used for grouping these parameters in the system. */
	static const std::string& CATEGORY();
	static const std::string& CATEGORY_STREAM();

	AravisGenICamRegistry();

	~AravisGenICamRegistry() = default;

private:
	void registerAllParameters();
};