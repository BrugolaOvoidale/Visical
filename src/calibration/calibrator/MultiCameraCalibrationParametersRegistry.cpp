#include "MultiCameraCalibrationParametersRegistry.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/enum/ParameterEnum.hpp>
#include <parameter/numeric/ParameterNumeric.hpp>
#include <parameter/bool/ParameterBool.hpp>
#include "MultiCameraCalibrationParameters.hpp"


/////////////////////////////////////////////////////////////

const std::string MultiCameraCalibrationParametersRegistry::CATEGORY{ "multi_camera_calibration" };

/////////////////////////////////////////////////////////////

MultiCameraCalibrationParametersRegistry::MultiCameraCalibrationParametersRegistry()
	: ParameterRegistry()
{
	registerAllParameters();
}

/////////////////////////////////////////////////////////////

void MultiCameraCalibrationParametersRegistry::registerAllParameters()
{
	// Minimum corners for PnP
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_corners_for_pnp",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::minCornersForPnP,
			1,
			std::nullopt,
			1,
			"Minimum corners for PnP",
			std::nullopt,
			"Sets the minimum number of detected calibration board corners required "
			"to solve PnP pose estimation for a view. "
			"Higher values require fuller board visibility and improve pose reliability, "
			"while lower values allow estimation from partially occluded views."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Minimum shared frames for edge
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"min_shared_frames_for_edge",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::minSharedFramesForEdge,
			1,
			std::nullopt,
			1,
			"Minimum shared frames for edge",
			std::nullopt,
			"Sets the minimum number of synchronized frames in which two cameras "
			"must observe the calibration target together to create a relative pose edge "
			"in the calibration graph. "
			"Higher values reduce noisy pairwise links, while lower values help connect "
			"cameras with limited overlap."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Maximum PnP reprojection error
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"max_pnp_reproj_error",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::maxPnPReprojError,
			0.0,
			std::nullopt,
			0.1,
			"Maximum PnP reprojection error",
			"px",
			"Sets the maximum allowed reprojection error in pixels when accepting "
			"a PnP pose estimate. "
			"Estimates exceeding this threshold are rejected as inaccurate or corrupted. "
			"Lower values enforce stricter pose accuracy, while higher values retain "
			"more candidate poses in noisy conditions."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Huber loss delta
	{
		std::shared_ptr<Parameter> aParam = ParameterDouble::create(
			"huber_loss_delta",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::huberLossDelta,
			0.0,
			std::nullopt,
			0.1,
			"Huber loss delta",
			"px",
			"Sets the residual threshold in pixels where the Huber loss function "
			"transitions from quadratic behavior to linear behavior during optimization. "
			"Residuals below this threshold are weighted quadratically for smooth convergence, "
			"while larger residuals are scaled linearly to limit outlier influence. "
			"Smaller values increase robustness against corner detection outliers."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Use Ransac PnP
	{
		std::shared_ptr<Parameter> aParam = ParameterBool::create(
			"use_ransac_pnp",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::useRansacPnP,
			"Use Ransac PnP",
			std::nullopt,
			"Enables RANSAC-based PnP estimation to reject false or "
			"outlier 2D-to-3D corner correspondences when computing camera poses. "
			"Enabling this improves robustness against misdetections and clutter, "
			"while disabling it uses standard PnP across all detected corners."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Maximum solver iterations
	{
		std::shared_ptr<Parameter> aParam = ParameterInt::create(
			"max_solver_iterations",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::maxSolverIterations,
			1,
			std::nullopt,
			1,
			"Maximum solver iterations",
			std::nullopt,
			"Sets the maximum number of iterations performed by the nonlinear "
			"optimization solver during multi-camera calibration refinement. "
			"Higher values allow more thorough convergence on complex camera graphs "
			"at the cost of longer processing time."
		);

		registerParameter(
			aParam->getParameterView()
		);
	}

	// Solver verbose
	{
		std::shared_ptr<Parameter> aParam = ParameterBool::create(
			"solver_verbose",
			CATEGORY,
			AccessMode::READWRITE,
			VisibilityLevel::BASIC,
			MultiCameraCalibrationParameters::Defaults::solverVerbose,
			"Solver verbose",
			std::nullopt,
			"Enables more detailed logging output from the optimization solver during "
			"calibration. "
		);

		registerParameter(
			aParam->getParameterView()
		);
	}
}
