#include "MultiCameraController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/multi_camera/MultiCameraPage.hpp>
#include <mvc/view/detection_calibration/multi_camera/rig_overview/RigOverview.hpp>
#include <mvc/view/detection_calibration/multi_camera/rig_overview/camera_calibration_card/CameraCalibrationCard.hpp>
#include <mvc/view/detection_calibration/multi_camera/rig_overview/camera_calibration_card/CameraCalibrationCardEvents.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/MultiCameraCalibrationPage.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>
#include <frame_set/FrameSet.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include "detection/MultiCameraDetectionController.hpp"
#include "calibration/MultiCameraCalibrationController.hpp"

#include <UtilityFunctions.hpp>
#include <calibration/calibrator/MultiCameraCalibrator.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationOperation.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationCamerasPanel.hpp>
#include <mvc/controller/detection_calibration/monocular/calibration/operation/CalibrationOperationUtility.hpp>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>
#include "detection/operation/MultiCameraDetectionOperationUtility.hpp"


MultiCameraController::MultiCameraController(
	MultiCameraPage* view,
	const std::shared_ptr<CameraManager>& cameraManager,
	const SharedObject<Rig>& rig,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger),
	rig_(rig)
{
	if (!view)
		throw std::invalid_argument("monoviewcularView is nullptr");

	view_ = view;

	init(cameraManager);
}

MultiCameraController::~MultiCameraController() = default;

////////////////////////////////////////////////////////

void MultiCameraController::init(const std::shared_ptr<CameraManager>& cameraManager)
{
	rig_.subscribe(MSG_OBJECT_CHANGED, &MultiCameraController::onRigChanged, this);

	detectionController_ = std::make_unique<MultiCameraDetectionController>(
		view_->GetDetectionPage(),
		cameraManager,
		rig_,
		getLogger()
	);

	calibrationController_ = std::make_unique<MultiCameraCalibrationController>(
		view_->GetCalibrationPage(),
		rig_,
		getLogger()
	);

	// Event bindings
	view_->Bind(GUI_ACCEPT_DATASET, &MultiCameraController::OnAcceptDataset, this);
	view_->Bind(GUI_CC_LOAD, &MultiCameraController::OnLoadCalibrationCard, this);
	view_->Bind(GUI_CC_SAVE, &MultiCameraController::OnSaveCalibrationCard, this);
}

void MultiCameraController::shutdownImpl()
{
	detectionController_->shutdown();

	calibrationController_->shutdown();
}

//
void MultiCameraController::AcceptDataset()
{
	const bool success = calibrationController_->setDataset(
		detectionController_->getEvaluatedFrameSets()
	);

	if (success)
		view_->GoToPage(view_->GetCalibrationPage());
}

void MultiCameraController::OnAcceptDataset(const wxCommandEvent& event)
{
	AcceptDataset();
}

//
void MultiCameraController::LoadCalibrationCard(const wxCommandEvent& event)
{
	wxString message = "Load calibration .json File";
	wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

	std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
	if (!wxFilePath.has_value())
		return; // user canceled save dialog

	TaskResultP<CalibratedCamera> camera = CalibrationOperationUtility::loadCalibration(wxFilePath->ToStdString());

	updateLogs(camera.takeLogs());

	if (!camera.isSuccess())
		return;

	const Rig oldRig = rig_.get();
	std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics = oldRig.camerasIntrinsics();
	std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras = oldRig.calibratedCameras();
	const std::string cameraId = event.GetString().ToStdString();

	// Check image size mismatch
	{
		const cv::Size oldImgSize = camerasIntrinsics.at(cameraId).imageSize();
		const cv::Size newImgSize = camera.getPayload().imageSize();
		if (oldImgSize != newImgSize)
		{
			view_->ShowError(
				wxString::Format(
					"Camera '%s' has image size (%d ; %d), but loaded calibration has (%d ; %d).",
					cameraId, oldImgSize.width, oldImgSize.height, newImgSize.width, newImgSize.height
				),
				"Image size mismatch"
			);

			return;
		}
	}

	// Check distortion type mismatch
	{
		const DistortionModel::Type oldType = camerasIntrinsics.at(cameraId).distortionModel().type();
		const DistortionModel::Type newType = camera.getPayload().distortionModel().type();
		if (oldType != newType)
		{
			view_->ShowError(
				wxString::Format(
					"Camera '%s' has distortion type '%s', but loaded calibration has '%s'.",
					cameraId, UtilityFunctions::stringFromEnum(oldType).value(), UtilityFunctions::stringFromEnum(newType).value()
				),
				"Distortion type mismatch"
			);

			return;
		}
	}

	calibratedCameras.insert_or_assign(cameraId, camera.takePayload());

	rig_.set({
		oldRig.referenceCameraId(),
		oldRig.camerasIntrinsics(),
		std::move(calibratedCameras)
		});
}

void MultiCameraController::OnLoadCalibrationCard(const wxCommandEvent& event)
{
	LoadCalibrationCard(event);
}

//
void MultiCameraController::SaveCalibrationCard(const wxCommandEvent& event)
{
	wxString message = "Save calibration .json File";
	wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

	std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
	if (!wxFilePath.has_value())
		return; // user canceled save dialog

	const Rig rig = rig_.get();
	const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();
	const std::string cameraId = event.GetString().ToStdString();

	if (!calibratedCameras.contains(cameraId))
		return;

	TaskResult saveRes = CalibrationOperationUtility::saveCalibration(
		wxFilePath->ToStdString(),
		calibratedCameras.at(cameraId).object()
	);

	updateLogs(saveRes.takeLogs());
}

void MultiCameraController::OnSaveCalibrationCard(const wxCommandEvent& event)
{
	SaveCalibrationCard(event);
}

//
void MultiCameraController::RigChanged()
{
	const Rig newRig = rig_.get();
	const std::vector<wxString> oldCamerasIds = view_->GetRigOverview()->GetCamerasIds();
	const std::vector<std::string> newCamerasIds = newRig.camerasIds();
	const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = newRig.calibratedCameras();

	for (const auto& id : newCamerasIds)
	{
		const wxString wxCamId{ id };

		const bool found = std::find(oldCamerasIds.begin(), oldCamerasIds.end(), wxCamId) != oldCamerasIds.end();

		// It is new, add
		if (!found)
		{
			view_->GetRigOverview()->AddCamera(wxCamId);

			CameraCalibrationCard* card = view_->GetRigOverview()->GetCard(wxCamId);
			const CameraIntrinsics& camIntriniscs = newRig.camerasIntrinsics().at(id);
			const cv::Size imgSize = camIntriniscs.imageSize();

			card->SetImageResolution(imgSize.width, imgSize.height);
			card->SetDistortionType(UtilityFunctions::stringFromEnum(camIntriniscs.distortionModel().type()).value());
		}
	}

	for (const auto& wxCamId : oldCamerasIds)
	{
		const std::string camId{ wxCamId.ToStdString()};

		const bool found = std::find(newCamerasIds.begin(), newCamerasIds.end(), camId) != newCamerasIds.end();

		// New vector does not have it, remove
		if (!found)
		{
			view_->GetRigOverview()->RemoveCamera(wxCamId);
		}
		else
		{
			CameraCalibrationCard* card = view_->GetRigOverview()->GetCard(wxCamId);

			if (calibratedCameras.contains(camId))
				card->SetCalibrationInfo(calibratedCameras.at(camId));
			else
				card->Clear();

			const CameraIntrinsics& camIntriniscs = newRig.camerasIntrinsics().at(camId);
			const cv::Size imgSize = camIntriniscs.imageSize();

			card->SetImageResolution(imgSize.width, imgSize.height);
			card->SetDistortionType(UtilityFunctions::stringFromEnum(camIntriniscs.distortionModel().type()).value());
		}
	}

	//

	bool allRigCalibrated = true;

	for (const auto& id : newCamerasIds)
	{
		if (!calibratedCameras.contains(id))
		{
			allRigCalibrated = false;
			break;
		}
	}

	if (allRigCalibrated)
	{
		view_->EnablePage(
			view_->GetDetectionPage()
		);

		view_->EnablePage(
			view_->GetCalibrationPage()
		);
	}
	else
	{
		view_->GoToPage(view_->GetRigOverview());

		view_->DisablePage(
			view_->GetDetectionPage(),
			"Step disabled until all cameras in the rig are calibrated."
		);

		view_->DisablePage(
			view_->GetCalibrationPage(),
			"Step disabled until all cameras in the rig are calibrated."
		);
	}
}

void MultiCameraController::onRigChanged(const Message& message)
{
	wxTheApp->CallAfter([this]() {
		RigChanged();
	});
}
