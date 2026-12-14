#include "CameraExtrinsicsRegistry.hpp"
#include <parameter/numeric/ParameterNumeric.hpp>


/////////////////////////////////////////////////////////////

const std::string CameraExtrinsicsRegistry::CATEGORY_ROTATION{ "rotation" };

const std::string CameraExtrinsicsRegistry::CATEGORY_TRANSLATION{ "translation" };

/////////////////////////////////////////////////////////////

CameraExtrinsicsRegistry::CameraExtrinsicsRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void CameraExtrinsicsRegistry::registerAllParameters()
{
	// Rotation X (Rodrigues)
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"rotation_x",
			CATEGORY_ROTATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.0001,
			"Rotation X",
			"rad",
			"X component of the Rodrigues rotation vector describing "
			"the orientation of this camera relative to the reference camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Rotation Y (Rodrigues)
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"rotation_y",
			CATEGORY_ROTATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.0001,
			"Rotation Y",
			"rad",
			"Y component of the Rodrigues rotation vector describing "
			"the orientation of this camera relative to the reference camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Rotation Z (Rodrigues)
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"rotation_z",
			CATEGORY_ROTATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.0001,
			"Rotation Z",
			"rad",
			"Z component of the Rodrigues rotation vector describing "
			"the orientation of this camera relative to the reference camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Roll
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"roll",
			CATEGORY_ROTATION,
			AccessMode::READONLY,
			VisibilityLevel::BASIC,
			0.0,
			-180.0,
			180.0,
			0.01,
			"Roll",
			"°",
			"Rotation about the Z axis of this camera relative to the reference camera. "
			"Near pitch ±90° (gimbal lock), roll and yaw become numerically ill-defined "
			"(they trade off against each other). "
			"For a calibration rig this is only a real concern if a camera is mounted "
			"looking straight up/down relative to the reference"
		);
		registerParameter(aParam->getParameterView());
	}

	// Pitch
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"pitch",
			CATEGORY_ROTATION,
			AccessMode::READONLY,
			VisibilityLevel::BASIC,
			0.0,
			-90.0,
			90.0,
			0.01,
			"Pitch",
			"°",
			"Rotation about the Y axis of this camera relative to the reference camera."
		);
		registerParameter(aParam->getParameterView());
	}

	// Yaw
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"yaw",
			CATEGORY_ROTATION,
			AccessMode::READONLY,
			VisibilityLevel::BASIC,
			0.0,
			-180.0,
			180.0,
			0.01,
			"Yaw",
			"°",
			"Rotation about the Z axis of this camera relative to the reference camera. "
			"Near pitch ±90° (gimbal lock), roll and yaw become numerically ill-defined "
			"(they trade off against each other). "
			"For a calibration rig this is only a real concern if a camera is mounted "
			"looking straight up/down relative to the reference"
		);
		registerParameter(aParam->getParameterView());
	}

	// Translation X
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"translation_x",
			CATEGORY_TRANSLATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.001,
			"Translation X",
			"mm",
			"X component of the translation vector from the reference camera to this camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Translation Y
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"translation_y",
			CATEGORY_TRANSLATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.001,
			"Translation Y",
			"mm",
			"Y component of the translation vector from the reference camera to this camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Translation Z
	{
		std::shared_ptr<ParameterDouble> aParam = ParameterDouble::create(
			"translation_z",
			CATEGORY_TRANSLATION,
			AccessMode::READWRITE,
			VisibilityLevel::INTERMEDIATE,
			0.0,
			std::nullopt,
			std::nullopt,
			0.001,
			"Translation Z",
			"mm",
			"Z component of the translation vector from the reference camera to this camera."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
