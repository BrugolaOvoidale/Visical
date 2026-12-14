#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing frame-set RMS error validation parameters.
 */
class FrameSetRMSErrorCheckRegistry : public ParameterRegistry
{
public:
	/** @brief Category string used for grouping these parameters. */
	static const std::string CATEGORY;

	FrameSetRMSErrorCheckRegistry();

	~FrameSetRMSErrorCheckRegistry() = default;

private:
	void registerAllParameters();
};