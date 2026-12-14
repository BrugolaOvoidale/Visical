#pragma once
#include "../../BaseController.hpp"
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>


// Forward declarations
class MultiCameraPage;
class CameraManager;
class CameraIntrinsics;
class BoardGeometryConfiguration;
class ControllerLogger;
class MultiCameraDetectionController;
class MultiCameraCalibrationController;
class wxCommandEvent;


class MultiCameraController : public BaseController
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	MultiCameraController(
		MultiCameraPage* view,
		const std::shared_ptr<CameraManager>& cameraManager,
		const SharedObject<Rig>& rig,
		const std::shared_ptr<Logger>& logger = nullptr
	);

	~MultiCameraController();

private:
	void init(const std::shared_ptr<CameraManager>& cameraManager);
	
	// Gracefuly shutdown internal resources.
	void shutdownImpl() override;


	//-----------------------------------------------------------------------------
	// View events
	//-----------------------------------------------------------------------------

	// Accept dataset to calibration step
	void AcceptDataset();
	void OnAcceptDataset(const wxCommandEvent& event);

	// Load calibration for a camera
	void LoadCalibrationCard(const wxCommandEvent& event);
	void OnLoadCalibrationCard(const wxCommandEvent& event);

	// Save calibration for a camera
	void SaveCalibrationCard(const wxCommandEvent& event);
	void OnSaveCalibrationCard(const wxCommandEvent& event);


	//-----------------------------------------------------------------------------
	// Messages
	//-----------------------------------------------------------------------------

	//
	void RigChanged();
	void onRigChanged(const Message& message);

private:
	MultiCameraPage* view_;

	SharedObject<Rig> rig_;

	std::unique_ptr<MultiCameraDetectionController> detectionController_;

	std::unique_ptr<MultiCameraCalibrationController> calibrationController_;
};