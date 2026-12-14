#pragma once
#include "../../BaseController.hpp"
#include <mvc/model/detection_calibration/common/Rig.hpp>


// Forward declarations
class MonocularPage;
template <typename T> class SharedObject;
class CameraManager;
class CameraIntrinsics;
class BoardGeometryConfiguration;
class ControllerLogger;
class DetectionController;
class CalibrationController;
class wxCommandEvent;


/**
 * @brief Orchestrates the higher-level of the Monocular stage.
 */
class MonocularController : public BaseController
{
public:
	//-----------------------------------------------------------------------------
	// Constructor/Destructor
	//-----------------------------------------------------------------------------

	/**
	 * @brief Constructor for the MonocularController.
	 * @param view Pointer to the view.
	 * @param rig Shared container for rig.
	 * @param logger Optional logger.
	 */
	MonocularController(
		MonocularPage* view,
		const std::shared_ptr<CameraManager>& cameraManager,
		const SharedObject<Rig>& rig,
		const std::shared_ptr<Logger>& logger = nullptr
	);

	~MonocularController();


	//-----------------------------------------------------------------------------
	// Class operators
	//-----------------------------------------------------------------------------

private:
	void init(
		const std::shared_ptr<CameraManager>& cameraManager,
		const SharedObject<Rig>& rig
	);

	// Gracefuly shutdown internal resources.
	void shutdownImpl() override;


	//-----------------------------------------------------------------------------
	// View events
	//-----------------------------------------------------------------------------

	// Accept dataset to calibration step
	void AcceptDataset();
	void OnAcceptDataset(const wxCommandEvent& event);

private:
	MonocularPage* view_;

	std::unique_ptr<DetectionController> detectionController_;

	std::unique_ptr<CalibrationController> calibrationController_;
};