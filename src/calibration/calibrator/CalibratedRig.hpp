#pragma once
#include <map>
#include <vector>
#include <frame_set/FrameSet.hpp>
#include "CalibratedFrameSet.hpp"
#include "CameraId.hpp"
#include "../Pose.hpp"


/**
 * @brief Encapsulates the calibration results and pose graph for a camera rig.
 *
 * Stores the reference camera ID, overall reprojection error, per-frame-set
 * calibration outcomes, and per-camera calibration states.
 */
class CalibratedRig
{
public:
	//-----------------------------------------------------------------------------
	// Auxiliary classes
	//-----------------------------------------------------------------------------

	/**
	 * @brief Calibration result for a single camera within the rig.
	 *
	 * Holds connection status relative to the reference camera, pose in the
	 * reference frame, and RMS reprojection error.
	 */
	class Camera
	{
	public:
		//-------------------------------------------------------------------------
		// Constructor/Destructor
		//-------------------------------------------------------------------------

		/**
		 * @brief Constructs a connected calibrated camera entry.
		 * @param rmsError Root Mean Square reprojection error for the camera.
		 * @param pose Camera pose relative to the reference camera frame.
		 */
		Camera(
			double rmsError,
			Pose pose
		);

		~Camera() = default;

		//-------------------------------------------------------------------------
		// Construction from factories
		//-------------------------------------------------------------------------

		/**
		 * @brief Creates a camera entry marked as unconnected to the reference.
		 * @return A Camera instance representing an unconnected camera.
		 */
		static Camera unconneted();

		//-------------------------------------------------------------------------
		// Class operators
		//-------------------------------------------------------------------------

		/** @brief Returns true if the camera has a valid path to the reference. */
		bool isConnected() const;

		/** @brief Returns the Root Mean Square (RMS) reprojection error. */
		double rmsError() const;

		/** @brief Returns the camera pose relative to the reference frame. */
		const Pose& pose() const;

	private:
		// Default constructor for internal factory construction.
		Camera() = default;

	private:
		// True if connected to the reference camera; false if no observation path exists.
		bool connected_;

		// Camera pose relative to the reference camera (world = reference frame).
		Pose pose_;

		// Average reprojection error for the camera.
		double rmsError_;
	};


	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	/**
	 * @brief Constructs a CalibratedRig with calibration results.
	 * @param referenceCamera ID of the camera defining the reference coordinate frame.
	 * @param reprojErr Overall Root Mean Square (RMS) reprojection error.
	 * @param frameSets Map of calibrated frame sets keyed by frame set ID.
	 * @param cameras Map of calibrated camera entries keyed by camera ID.
	 */
	CalibratedRig(
		CameraId referenceCamera,
		double reprojErr,
		std::map<FrameSetId, CalibratedFrameSet> frameSets,
		std::map<CameraId, Camera> cameras
	);

	~CalibratedRig() = default;


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

	/** @brief Returns the ID of the reference camera. */
	CameraId referenceCamera() const;

	/** @brief Returns the overall Root Mean Square (RMS) reprojection error. */
	double reprojectionError() const;

	/** @brief Returns the map of calibrated frame sets keyed by frame set ID. */
	const std::map<FrameSetId, CalibratedFrameSet>& frameSets() const;

	/** @brief Returns the map of calibrated cameras keyed by camera ID. */
	const std::map<CameraId, Camera>& cameras() const;

	/** @brief Returns IDs of frame sets dropped during calibration. */
	std::vector<FrameSetId> droppedFrames() const;

	/** @brief Returns IDs of cameras not connected to the reference camera. */
	std::vector<CameraId> unconnectedCameras() const;

private:
	// ID of the reference camera defining the world frame.
	CameraId referenceCamera_;

	// Overall RMS reprojection error across the rig.
	double reprojErr_;

	// Calibrated frame sets keyed by frame set ID.
	std::map<FrameSetId, CalibratedFrameSet> frameSets_;

	// Calibrated cameras keyed by camera ID.
	std::map<CameraId, Camera> cameras_;
};