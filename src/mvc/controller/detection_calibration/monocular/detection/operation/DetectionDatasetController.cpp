#include "DetectionDatasetController.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <gui_elements/progress_reporter/RunWithProgress.hpp>
#include "DetectionDatasetSettings.hpp"
#include "DetectionDatasetUtility.hpp"


DetectionDatasetController::DetectionDatasetController(
    DetectionDatasetPanel* view,
	const std::shared_ptr<DetectionModel>& model,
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

DetectionDatasetController::~DetectionDatasetController() = default;

///////////////////////////////////////////////////////

void DetectionDatasetController::loadSettings()
{
    TaskResultP<DetectionDatasetSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.getLogs());

    if (!loadRes.isSuccess())
        return;

    DetectionDatasetSettings::DTO data = loadRes.getPayload();

    model_->setAutoCapture(data.autoCapture);

    view_->SetAutoCapture(data.autoCapture);
}

void DetectionDatasetController::saveSettings()
{
    DetectionDatasetSettings::DTO data;
    data.autoCapture = model_->getAutoCapture();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.getLogs());
}

///////////////////////////////////////////////////////

void DetectionDatasetController::init()
{
    settings_ = std::make_unique<DetectionDatasetSettings>("detection");

    utility_ = std::make_unique<DetectionDatasetUtility>();

    view_->Bind(GUI_SAVE_IMAGE, &DetectionDatasetController::OnSaveImage, this);
    view_->Bind(GUI_AUTO_CAPTURE, &DetectionDatasetController::OnAutoCapture, this);

    loadSettings();
}

void DetectionDatasetController::shutdownImpl()
{
}

//
void DetectionDatasetController::SaveImage()
{
    std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>> boards = model_->detections().getAll();
    if (boards.empty())
        return;

    const int totalImages = static_cast<int>(boards.size());

    std::optional<wxString> wxFolderPath = view_->OpenDirDialog("Save images");
    if (!wxFolderPath.has_value())
        return; // user canceled save dialog

    const std::string folderPath = wxFolderPath.value().ToStdString();

    RunWithProgress<TaskResult>(
        ProgressReporter::create(view_, "Saving images", "Preparing...", totalImages),
        [this, folderPath, boards = std::move(boards)](const std::shared_ptr<ProgressReporter>& reporter) -> TaskResult
        {
            return DetectionDatasetUtility::saveImages(folderPath, boards, reporter);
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

void DetectionDatasetController::OnSaveImage(const wxCommandEvent& event)
{
    SaveImage();
}

//
void DetectionDatasetController::AutoCapture(const wxCommandEvent& event)
{
    model_->setAutoCapture(
        static_cast<bool>(event.GetInt())
    );
}

void DetectionDatasetController::OnAutoCapture(const wxCommandEvent& event)
{
    AutoCapture(event);
}
