#pragma once
#include <parameter/ParameterRegistry.hpp>


/**
 * @brief Registry for managing rig external parameters (extrinsics).
 */
class CameraExtrinsicsRegistry : public ParameterRegistry
{
public:
	/** * @brief The category identifier used for grouping these parameters in the system. */
	static const std::string CATEGORY_ROTATION;
	static const std::string CATEGORY_TRANSLATION;

	CameraExtrinsicsRegistry();

	~CameraExtrinsicsRegistry() = default;

private:
	void registerAllParameters();
};