#include "MonocularController.hpp"
#include <mvc/view/detection_calibration/monocular/MonocularPage.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/CalibrationPage.hpp>
#include "detection/DetectionController.hpp"
#include "calibration/CalibrationController.hpp"


MonocularController::MonocularController(
	MonocularPage* view,
	const std::shared_ptr<CameraManager>& cameraManager,
	const SharedObject<Rig>& rig,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("monoviewcularView is nullptr");

	view_ = view;

	init(cameraManager, rig);
}

MonocularController::~MonocularController() = default;

////////////////////////////////////////////////////////

void MonocularController::init(
	const std::shared_ptr<CameraManager>& cameraManager,
	const SharedObject<Rig>& rig)
{
	detectionController_ = std::make_unique<DetectionController>(
		view_->GetDetectionPage(),
		cameraManager,
		rig,
		getLogger()
	);

	calibrationController_ = std::make_unique<CalibrationController>(
		view_->GetCalibrationPage(),
		rig,
		getLogger()
	);

	// View events
	view_->Bind(GUI_ACCEPT_DATASET, &MonocularController::OnAcceptDataset, this);
}

void MonocularController::shutdownImpl()
{
	detectionController_->shutdown();

	calibrationController_->shutdown();
}

void MonocularController::AcceptDataset()
{
	const bool success = calibrationController_->setDataset(
		detectionController_->getEvaluatedBoards(),
		view_->GetDetectionPage()->GetDetectionOperation()->GetCamerasPanel()->GetSelectedCamera().ToStdString()
	);

	if (success)
		view_->GoToPage(view_->GetCalibrationPage());
}

void MonocularController::OnAcceptDataset(const wxCommandEvent& event)
{
	AcceptDataset();
}