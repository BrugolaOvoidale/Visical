#include "MultiCameraDetectionDatasetController.hpp"
#include <gui_elements/progress_reporter/RunWithProgress.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/operation/DetectionDatasetSettings.hpp>
#include "MultiCameraDetectionDatasetUtility.hpp"


MultiCameraDetectionDatasetController::MultiCameraDetectionDatasetController(
    DetectionDatasetPanel* view,
	const std::shared_ptr<MultiCameraDetectionModel>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	view_ = view;

	model_ = model;

	init();
}

MultiCameraDetectionDatasetController::~MultiCameraDetectionDatasetController() = default;

///////////////////////////////////////////////////////

void MultiCameraDetectionDatasetController::loadSettings()
{
    TaskResultP<DetectionDatasetSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.getLogs());

    if (!loadRes.isSuccess())
        return;

    DetectionDatasetSettings::DTO data = loadRes.getPayload();

    model_->setAutoCapture(data.autoCapture);

    view_->SetAutoCapture(data.autoCapture);
}

void MultiCameraDetectionDatasetController::saveSettings()
{
    DetectionDatasetSettings::DTO data;
    data.autoCapture = model_->getAutoCapture();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.getLogs());
}

///////////////////////////////////////////////////////

void MultiCameraDetectionDatasetController::init()
{
    settings_ = std::make_unique<DetectionDatasetSettings>("multi_camera_detection");

    view_->Bind(GUI_SAVE_IMAGE, &MultiCameraDetectionDatasetController::OnSaveImage, this);
    view_->Bind(GUI_AUTO_CAPTURE, &MultiCameraDetectionDatasetController::OnAutoCapture, this);

    loadSettings();
}

void MultiCameraDetectionDatasetController::shutdownImpl()
{
}

//
void MultiCameraDetectionDatasetController::SaveImage()
{
    std::map<EvaluatedFrameSetMap::Id, std::shared_ptr<EvaluatedFrameSet>> sets = model_->detections().getAll();
    if (sets.empty())
        return;

    std::optional<wxString> wxFolderPath = view_->OpenDirDialog("Save images");
    if (!wxFolderPath.has_value())
        return; // user canceled save dialog

    const std::string folderPath = wxFolderPath.value().ToStdString();

    // Count total images for determinate progress
    size_t totalImages = 0;
    for (const auto& [_, evalSet] : sets)
        totalImages += evalSet->object()->frameSet().size();

    RunWithProgress<TaskResult>(
        ProgressReporter::create(view_, "Saving images", "Preparing...", static_cast<int>(totalImages)),
        [this, folderPath, sets = std::move(sets)](const std::shared_ptr<ProgressReporter>& reporter) -> TaskResult
        {
            return MultiCameraDetectionDatasetUtility::saveImages(folderPath, sets, reporter);
        },
        [this, folderPath](std::optional<TaskResult> saveRes)
        {
            if (!saveRes.has_value())
            {
                // User cancelled
                view_->ShowError("Save cancelled");

                return;
            }

            if (!saveRes->isSuccess())
                view_->ShowError("Failed to save images");
            else
                view_->ShowSuccess("Successfully saved images in " + folderPath);

            updateLogs(saveRes->takeLogs());
        }
    );
}

void MultiCameraDetectionDatasetController::OnSaveImage(const wxCommandEvent& event)
{
    SaveImage();
}

//
void MultiCameraDetectionDatasetController::AutoCapture(const wxCommandEvent& event)
{
    model_->setAutoCapture(
        static_cast<bool>(event.GetInt())
    );
}

void MultiCameraDetectionDatasetController::OnAutoCapture(const wxCommandEvent& event)
{
    AutoCapture(event);
}
