#include "CalibrationOperationController.hpp"
#include <cinttypes>
#include <vector>
#include <wx/app.h>
#include <ImageConverter.hpp>
#include <calibration/Board.hpp>
#include <calibration/BoardRenderer.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModel.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModelMessages.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/camera_model/plugins/CameraFOVCoverageCheck/CameraFOVCoverageCheck.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/FOVCoverageCheckPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationOperation.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationSummaryPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationSummaryPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetActions.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationCamerasPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationCamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryDTO.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/controller/Settings.hpp>
#include <mvc/controller/detection_calibration/common/PluginRenderer.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <gui_elements/selection_toolbar/SelectionToolbarMessages.hpp>
#include "CalibrationOperationUtility.hpp"
#include "CalibrationOperationSettings.hpp"
#include "../../../common/EvaluationController.hpp"


static const wxString METADATA_MAX_ERROR{ "Max. pixel error" };

///////////////////////////////////////////////////////////////////

CalibrationOperationController::CalibrationOperationController(
	CalibrationOperation* view,
	const std::shared_ptr<CalibrationModel>& model,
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

CalibrationOperationController::~CalibrationOperationController() = default;

///////////////////////////////////////////////////////////////////

void CalibrationOperationController::setDataset(
    const std::vector<std::shared_ptr<Board>>& boards,
    const std::string& tag,
    bool startCalibration)
{
    model_->setDataset(boards, tag);

    view_->GetDatasetPanel()->RemoveAllEntries();

    view_->GetCamerasPanel()->RemoveAllImageDisplay();
    view_->GetCamerasPanel()->AddImageDisplay(tag);
    view_->GetCamerasPanel()->UseImageDisplay(tag);

    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

    view_->GetSummaryPanel()->SetCalibrationError(-1.0);

    view_->GetSummaryPanel()->SetParameters(
        {},
        CalibrationSummaryPanel::ParameterLocation::CAMERA_MATRIX
    );

    view_->GetSummaryPanel()->SetParameters(
        {},
        CalibrationSummaryPanel::ParameterLocation::DISTORTION_MODEL
    );

    UpdateBoards(model_->getWorkingDataset());

    if (startCalibration)
        StartCalibration();
}

void CalibrationOperationController::loadSettings()
{
    TaskResultP<CalibrationOperationSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    const CalibrationOperationSettings::DTO& data = loadRes.getPayload();

    view_->GetCamerasPanel()->DrawBoard(data.drawBoard);
    view_->GetCamerasPanel()->DrawMarks(data.drawMarks);
    view_->GetCamerasPanel()->DrawWCS(data.drawWCS);

    evaluationController_->loadSettings();
}

void CalibrationOperationController::saveSettings()
{
    CalibrationOperationSettings::DTO data;
    data.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    data.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    data.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.takeLogs());

    evaluationController_->saveSettings();
}

///////////////////////////////////////////////////////////////////

void CalibrationOperationController::init()
{
	settings_ = std::make_shared<CalibrationOperationSettings>(
		"calibration",
		"calibration_settings.json"
	);

	evaluationController_ = std::make_unique<EvaluationController>(
		view_->GetEvaluationPanel(),
		std::static_pointer_cast<DatasetEvaluationEngine>(model_),
        "calibration",
		"calibration_settings.json",
		getLogger()
	);

    CalibrationCamerasPanel* camPanel = view_->GetCamerasPanel();

    pluginRenderer_ = std::make_unique<PluginRenderer>(camPanel);

    camPanel->RemoveAllImageDisplay();
    camPanel->AddImageDisplay(model_->getWorkingDatasetTag());
    camPanel->UseImageDisplay(model_->getWorkingDatasetTag());

    view_->Layout();

    // View Events
    view_->Bind(GUI_START_CALIBRATION, &CalibrationOperationController::OnStartCalibration, this);
    view_->Bind(GUI_SAVE_CALIBRATION, &CalibrationOperationController::OnSaveCalibration, this);
    view_->Bind(GUI_ENTRY_CLICK, &CalibrationOperationController::OnSelectBoard, this);
    view_->Bind(GUI_SET_ACTIVE_ENTRY, &CalibrationOperationController::OnSetActiveBoard, this);
    view_->Bind(GUI_SEL_TOOLBAR_ACTION, &CalibrationOperationController::OnDatasetAction, this);
    view_->Bind(GUI_DRAW_OPTION_CHANGED, &CalibrationOperationController::OnDrawOptionChanged, this);
    view_->Bind(GUI_UNDISTORT, &CalibrationOperationController::OnUndistort, this);
    view_->Bind(GUI_SEQUENCE_SHOW_DEB_RESULT, &CalibrationOperationController::OnShowPerSequenceDebugResult, this);

    // Model messages
    model_->subscribe(MSG_CALIBRATE_CAMERA, &CalibrationOperationController::onCameraCalibration, this);
    model_->subscribe(MSG_CALIB_BOARD_REEVALUATION, &CalibrationOperationController::onCalibrationBoardReevaluated, this);
    model_->subscribe(MSG_CAM_MODEL_REEVALUATION, &CalibrationOperationController::onCamModelReevaluated, this);
}

void CalibrationOperationController::shutdownImpl()
{
    model_->unsubscribe(MSG_CALIBRATE_CAMERA, &CalibrationOperationController::onCameraCalibration, this);
    model_->unsubscribe(MSG_CALIB_BOARD_REEVALUATION, &CalibrationOperationController::onCalibrationBoardReevaluated, this);
    model_->unsubscribe(MSG_CAM_MODEL_REEVALUATION, &CalibrationOperationController::onCamModelReevaluated, this);

    evaluationController_->shutdown();
}

void CalibrationOperationController::UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults)
{
    for (const auto& r : pluginResults)
    {
        view_->GetEvaluationPanel()->UpdatePluginResult(r);
    }
}

void CalibrationOperationController::UpdateCalibration(const CalibrationResult& calibrationResult)
{
    const EvaluatedCalibratedCamera& evaluatedCamera = calibrationResult.evaluatedCalibratedCamera();

    {
        const CalibratedCamera& calibratedCamera = evaluatedCamera.object();

        view_->GetSummaryPanel()->SetCalibrationError(calibratedCamera.reprojectionError());

        TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> params = CalibrationOperationUtility::cameraMatrixAsParameters(
            calibratedCamera.cameraMatrix()
        );

        updateLogs(params.takeLogs());

        view_->GetSummaryPanel()->SetParameters(
            params.tryGetPayload().value_or(std::vector<std::shared_ptr<ParameterInfo>>{}),
            CalibrationSummaryPanel::ParameterLocation::CAMERA_MATRIX
        );

        params = CalibrationOperationUtility::distortionModelAsParameters(
            calibratedCamera.distortionModel()
        );

        updateLogs(params.takeLogs());

        view_->GetSummaryPanel()->SetParameters(
            params.tryGetPayload().value_or(std::vector<std::shared_ptr<ParameterInfo>>{}),
            CalibrationSummaryPanel::ParameterLocation::DISTORTION_MODEL
        );
    }

    {
        const std::vector<EvaluatedCalibratedBoardEntry>& evalBoards = calibrationResult.evaluatedBoards();

        UpdateBoards(evalBoards);

        const std::optional<std::uint32_t> selectedEntry = view_->GetDatasetPanel()->GetSelectedEntry();

        for (const auto& e : evalBoards)
        {
            if (selectedEntry.has_value())
            {
                if (BoardMap::Id(selectedEntry.value()) == e.mapId())
                {
                    UpdatePluginResults(e.evaluatedCalibratedBoard().assessments());

                    break;
                }
            }
            else
            {
                UpdatePluginResults(e.evaluatedCalibratedBoard().assessments());
            }
        }
    }

    {
        UpdatePluginResults(evaluatedCamera.assessments());
    }

    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [pluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();
        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {

        }
        else
        {
            if (pluginId == wxString(CameraFOVCoverageCheck::ID.data()))
                updateFovCoveragePlugin(evaluatedCamera);
            else
                pluginRenderer_->render(pluginId.ToStdString(), evaluatedCamera);
        }
    }
}

void CalibrationOperationController::ClearCalibration()
{
    {
        CalibrationSummaryPanel* summaryPanel = view_->GetSummaryPanel();

        summaryPanel->SetCalibrationError(-1.0);
        summaryPanel->SetParameters(
            {},
            CalibrationSummaryPanel::ParameterLocation::CAMERA_MATRIX
        );
        summaryPanel->SetParameters(
            {},
            CalibrationSummaryPanel::ParameterLocation::DISTORTION_MODEL
        );
    }

    {
        EvaluationPanel* evaluationPanel = view_->GetEvaluationPanel();

        evaluationPanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        evaluationPanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
    }

    {
        CalibrationCamerasPanel* camerasPanel = view_->GetCamerasPanel();
        camerasPanel->GetAuxiliaryPanel()->ClearData();
    }
}

void CalibrationOperationController::UpdateBoard(const BoardMap::Entry& board)
{
    DatasetEntryDTO entryDTO(
        board.first.get(),
        wxEmptyString,
        DatasetEntryDTO::Status::NONE,
        DatasetEntryDTO::EvaluationStatus::NONE
    );

    const bool updateSuccess = view_->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        view_->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void CalibrationOperationController::UpdateBoards(const std::map<BoardMap::Id, std::shared_ptr<Board>>& boards)
{
    view_->Freeze();

    for (const auto& b : boards) UpdateBoard(b);

    view_->Thaw();
}

void CalibrationOperationController::UpdateBoard(const EvaluatedCalibratedBoardEntry& evalCalibBoard)
{
    DatasetEntryDTO::EvaluationStatus evalStatus;
    switch (evalCalibBoard.evaluatedCalibratedBoard().status())
    {
    case EvaluatedCalibratedBoard::Status::NOT_EVALUATED:
        evalStatus = DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED;

        break;

    case EvaluatedCalibratedBoard::Status::GOOD:
        evalStatus = DatasetEntryDTO::EvaluationStatus::GOOD;

        break;

    case EvaluatedCalibratedBoard::Status::HAS_ISSUES:
        evalStatus = DatasetEntryDTO::EvaluationStatus::HAS_ISSUES;

        break;
    }

    const wxString maxErrValue = wxString::Format("%.2f", evalCalibBoard.evaluatedCalibratedBoard().object().maxError());

    std::unordered_map<wxString, wxString> metadata;
    metadata.emplace(METADATA_MAX_ERROR, maxErrValue);

    DatasetEntryDTO entryDTO(
        evalCalibBoard.mapId().get(),
        wxString::Format("RMS error: %.4f", evalCalibBoard.evaluatedCalibratedBoard().object().RMSerror()),
        DatasetEntryDTO::Status::NONE,
        evalStatus,
        std::move(metadata)
    );

    const bool updateSuccess = view_->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        view_->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void CalibrationOperationController::UpdateBoards(const std::vector<EvaluatedCalibratedBoardEntry>& evalCalibBoards)
{
    view_->Freeze();

    for (const auto& e : evalCalibBoards) UpdateBoard(e);

    view_->Thaw();
}

BoardRenderer::DrawOptions CalibrationOperationController::getDrawOptions() const
{
    BoardRenderer::DrawOptions drawOptions;
    drawOptions.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    drawOptions.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    drawOptions.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    return drawOptions;
}

std::optional<CvImage> CalibrationOperationController::getCurrentImage() const
{
    std::optional<CvImage> fullImage;

    std::optional<std::uint32_t> mapId = view_->GetDatasetPanel()->GetSelectedEntry();

    if (mapId.has_value())
    {
        std::optional<std::shared_ptr<Board>> board = model_->getBoard(BoardMap::Id(mapId.value()));
        if (board.has_value())
        {
            fullImage = board->get()->image();
        }
    }

    return fullImage;
}

void CalibrationOperationController::updateFovCoveragePlugin(const EvaluatedCalibratedCamera& evaluatedCamera) const
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedCamera.assessments();

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == CameraFOVCoverageCheck::ID; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    CamerasPanel* camPanel = view_->GetCamerasPanel();

    auto* panel = dynamic_cast<FOVCoverageCheckPanel*>(camPanel->GetAuxiliaryPanel());

    if (!panel)
    {
        panel = new FOVCoverageCheckPanel(camPanel);

        camPanel->SetAuxiliaryPanel(panel);
    }

    std::optional<CvImage> currImg = getCurrentImage();

    std::unique_ptr<CvImage> fullImageToUse{ nullptr };
    if (currImg.has_value())
    {
        fullImageToUse = std::make_unique<CvImage>(std::move(currImg.value()));
    }
    else
    {
        const std::vector<CalibratedBoard>& boards = evaluatedCamera.object().calibratedBoards();
        if (!boards.empty())
            fullImageToUse = std::make_unique<CvImage>(boards.back().board().image());
    }

    if (fullImageToUse && !deb)
    {
        panel->SetFullImage(std::move(fullImageToUse));
    }
    else
    {
        panel->SetData(
            std::move(fullImageToUse),
            std::dynamic_pointer_cast<FOVCoverageCheckDebug>(deb)
        );
    }
}

//
void CalibrationOperationController::SelectEntry(const DatasetEntryEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();

    if (!view_->GetDatasetPanel()->IsEntrySelected())
    {
        camPanel->GetImageDisplay(model_->getWorkingDatasetTag())->ClearDisplay();

        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        return;
    }

    const std::uint32_t boardMapId = event.GetEntryId();

    std::optional<std::shared_ptr<Board>> opt_board = model_->getBoard(BoardMap::Id(boardMapId));
    if (!opt_board.has_value())
    {
        updateLogs(Log("Board id " + wxString::Format("%" PRIu32, boardMapId) + " does not exists"));

        return;
    }

    if (!view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        std::shared_ptr<Board> board = opt_board.value();

        CvImage img;
        if (view_->GetCamerasPanel()->IsUndistortChecked())
        {
            TaskResultP<CvImage> undistortedImage = model_->undistort(board->image());

            if (undistortedImage.isSuccess())
            {
                img = undistortedImage.takePayload();
            }
            else
            {
                img = BoardRenderer::render(*board, getDrawOptions());
            }

            updateLogs(undistortedImage.takeLogs());
        }
        else
        {
            img = BoardRenderer::render(*board, getDrawOptions());
        }

        camPanel->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(ImageConverter::toWx(img));
    }

    std::optional<CalibrationResult> opt_calibRes = model_->getLastCalibrationResult();
    if (!opt_calibRes.has_value())
        return;

    const CalibrationResult& calibRes = opt_calibRes.value();
    for (const auto& e : calibRes.evaluatedBoards())
    {
        if (e.mapId() == BoardMap::Id(boardMapId))
        {
            UpdatePluginResults(e.evaluatedCalibratedBoard().assessments());

            break;
        }
    }
}

void CalibrationOperationController::OnSelectBoard(const DatasetEntryEvent& event)
{
    SelectEntry(event);
}

//
void CalibrationOperationController::SetActiveBoard(const DatasetEntryEvent& event)
{
    const std::uint32_t boardMapId = event.GetEntryId();
    const BoardMap::Id mapId(boardMapId);
    const bool include = static_cast<bool>(event.GetInt());

    view_->SetUiState(CalibrationOperation::UiState::CALIBRATION);

    const bool success = model_->includeBoard(mapId, include);

    if (!success)
    {
        view_->SetUiState(CalibrationOperation::UiState::IDLE);

        updateLogs(Log("Board id " + wxString::Format("%" PRIu32, boardMapId) + " does not exists"));
    }

    if (!include)
        UpdateBoard({ mapId, model_->getBoard(mapId).value() });
}

void CalibrationOperationController::OnSetActiveBoard(const DatasetEntryEvent& event)
{
    SetActiveBoard(event);
}

//
void CalibrationOperationController::DatasetAction(const wxCommandEvent& event)
{
    std::optional<CalibrationResult> calibrationResult = model_->getLastCalibrationResult();
    if (calibrationResult.has_value())
        view_->SetUiState(CalibrationOperation::UiState::CALIBRATION);

    CalibrationDatasetActions::Action action = static_cast<CalibrationDatasetActions::Action>(event.GetInt());

    switch (action)
    {
    case CalibrationDatasetActions::Action::INCLUDE_ALL:
        model_->includeAllBoards();

        break;

    case CalibrationDatasetActions::Action::EXCLUDE_ALL:
        model_->includeAllBoards(false);

        break;

    case CalibrationDatasetActions::Action::INCLUDE_PROBLEMATIC:
        model_->includeProblematic();

        break;

    case CalibrationDatasetActions::Action::EXCLUDE_PROBLEMATIC:
        model_->includeProblematic(false);

        break;

    case CalibrationDatasetActions::Action::INVERT:
        model_->invertBoardInclusion();

        break;
    }

    if (calibrationResult.has_value())
    {
        const std::vector<EvaluatedCalibratedBoardEntry>& evaluatedBoards = calibrationResult->evaluatedBoards();
        std::unordered_set<BoardMap::Id> excluded = model_->excludedBoardsIds();

        for (const auto& e : evaluatedBoards)
        {
            BoardMap::Id mapId = e.mapId();

            if (excluded.contains(mapId))
                UpdateBoard({ mapId, model_->getBoard(mapId).value() });
            else
                UpdateBoard(e);
        }
    }
}

void CalibrationOperationController::OnDatasetAction(const wxCommandEvent& event)
{
    DatasetAction(event);
}

//
void CalibrationOperationController::StartCalibration()
{
    view_->SetUiState(CalibrationOperation::UiState::CALIBRATION);

    TaskEnqueueResult res = model_->calibrateCamera();

    if (res.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        view_->SetUiState(CalibrationOperation::UiState::IDLE);
    }

    updateLogs(res.takeLogs());
}

void CalibrationOperationController::OnStartCalibration(const wxCommandEvent& event)
{
    StartCalibration();
}

//
void CalibrationOperationController::SaveCalibration()
{
    std::optional<CalibrationResult> calibRes = model_->getLastCalibrationResult();
    if (!calibRes.has_value())
        return;

    wxString message = "Save calibration .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    TaskResult saveRes = CalibrationOperationUtility::saveCalibration(
        wxFilePath->ToStdString(),
        calibRes->evaluatedCalibratedCamera().object()
    );

    updateLogs(saveRes.takeLogs());
}

void CalibrationOperationController::OnSaveCalibration(const wxCommandEvent& event)
{
    SaveCalibration();
}

//
void CalibrationOperationController::ShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    CalibrationCamerasPanel* camPanel = view_->GetCamerasPanel();
    const std::string pluginId = event.GetString().ToStdString();
    const bool isChecked = static_cast<bool>(event.GetInt());

    std::optional<std::uint32_t> opt_mapId = view_->GetDatasetPanel()->GetSelectedEntry();

    // Convert and display board sequence deb result
    if (isChecked)
    {
        std::optional<CalibrationResult> calibRes = model_->getLastCalibrationResult();
        if (!calibRes.has_value())
            return;

        camPanel->UseAuxiliaryPanel();

        // Convert debug result
        if (pluginId == CameraFOVCoverageCheck::ID)
            updateFovCoveragePlugin(calibRes->evaluatedCalibratedCamera());
        else
            pluginRenderer_->render(pluginId, calibRes->evaluatedCalibratedCamera());
    }
    else
    {
        camPanel->UseImageDisplay();

        // No board to display if no rendered board
        if (!opt_mapId.has_value())
        {
            camPanel->GetImageDisplay(model_->getWorkingDatasetTag())->ClearDisplay();
        }
        else // ...fallback to displaying rendered board image
        {
            std::optional<std::shared_ptr<Board>> board = model_->getBoard(BoardMap::Id(opt_mapId.value()));

            if (board.has_value())
            {
                if (camPanel->IsUndistortChecked())
                {
                    TaskResultP<CvImage> undistortedImage = model_->undistort(board->get()->image());
                    
                    updateLogs(undistortedImage.takeLogs());

                    if (undistortedImage.isSuccess())
                    {
                        camPanel->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(
                            ImageConverter::toWx(undistortedImage.takePayload())
                        );
                    }
                }
                else
                {
                    camPanel->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(
                        ImageConverter::toWx(BoardRenderer::render(*board.value(), getDrawOptions()))
                    );
                }
            }
        }
    }
}

void CalibrationOperationController::OnShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    ShowPerSequenceDebugResult(event);
}

//
void CalibrationOperationController::Undistort(const wxCommandEvent& event)
{
    if (!view_->GetDatasetPanel()->IsEntrySelected())
        return;

    BoardMap::Id mapId(view_->GetDatasetPanel()->GetSelectedEntry().value());

    std::optional<std::shared_ptr<Board>> opt_board = model_->getBoard(mapId);
    if (!opt_board.has_value())
    {
        updateLogs(Log("Board id " + wxString::Format("%" PRIu32, mapId.get()) + " does not exists"));

        return;
    }

    std::shared_ptr<Board> board = opt_board.value();

    const bool isChecked = static_cast<bool>(event.GetInt());

    if (isChecked)
    {
        TaskResultP<CvImage> undistortedImage = model_->undistort(board->image());

        if (!undistortedImage.isSuccess())
        {
            updateLogs(undistortedImage.takeLogs());
            return;
        }

        view_->GetCamerasPanel()->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(
            ImageConverter::toWx(undistortedImage.takePayload())
        );
    }
    else
    {
        std::optional<std::shared_ptr<Board>> board = model_->getBoard(mapId);

        if (board.has_value())
        {
            view_->GetCamerasPanel()->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(
                ImageConverter::toWx(BoardRenderer::render(*board.value(), getDrawOptions()))
            );
        }
        else
        {
            updateLogs(Log("Board id " + wxString::Format("%" PRIu32, mapId.get()) + " does not exists"));

            view_->GetCamerasPanel()->GetImageDisplay(model_->getWorkingDatasetTag())->ClearDisplay();
        }
    }
}

void CalibrationOperationController::OnUndistort(const wxCommandEvent& event)
{
    Undistort(event);
}

//
void CalibrationOperationController::DrawOptionsChanged() const
{
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        return;

    if (view_->GetCamerasPanel()->IsUndistortChecked())
        return;

    std::optional<std::uint32_t> opt_boardResId = view_->GetDatasetPanel()->GetSelectedEntry();

    if (!opt_boardResId.has_value())
        return;

    BoardMap::Id mapId(opt_boardResId.value());

    std::shared_ptr<Board> board = model_->getBoard(mapId).value_or(nullptr);

    if (board)
    {
        view_->GetCamerasPanel()->GetImageDisplay(model_->getWorkingDatasetTag())->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*board, getDrawOptions()))
        );
    }
}

void CalibrationOperationController::OnDrawOptionChanged(wxCommandEvent& event)
{
    DrawOptionsChanged();
}

//
void CalibrationOperationController::cameraCalibration(const MessageTaskP<CalibrationResult>& msg)
{
    const MessageTaskBodyP<CalibrationResult>& body = msg.body();

    switch (body.status())
    {
        case MessageTaskBody::TaskStatus::PENDING:
        case MessageTaskBody::TaskStatus::REJECTED:
        case MessageTaskBody::TaskStatus::STARTED:
            break;

        case MessageTaskBody::TaskStatus::SUCCESS:
            UpdateCalibration(body.getPayload());
            view_->SetUiState(CalibrationOperation::UiState::IDLE);

            break;

        case MessageTaskBody::TaskStatus::FAIL:
            ClearCalibration();
            view_->SetUiState(CalibrationOperation::UiState::IDLE);

            break;
    }

    updateLogsMessage(msg);
}

void CalibrationOperationController::onCameraCalibration(const MessageTaskP<CalibrationResult>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        cameraCalibration(msg);
        });
}

//
void CalibrationOperationController::calibrationBoardReevaluated(const MessageP<std::vector<EvaluatedCalibratedBoardEntry>>& msg)
{
    const std::vector<EvaluatedCalibratedBoardEntry>& evalBoards = msg.body().getPayload();

    const std::optional<std::uint32_t> selectedEntry = view_->GetDatasetPanel()->GetSelectedEntry();

    for (const auto& e : evalBoards)
    {
        UpdateBoard(e);

        if (selectedEntry.has_value())
        {
            if (BoardMap::Id(selectedEntry.value()) == e.mapId())
                UpdatePluginResults(e.evaluatedCalibratedBoard().assessments());
        }
        else
        {
            UpdatePluginResults(e.evaluatedCalibratedBoard().assessments());
        }
    }
}

void CalibrationOperationController::onCalibrationBoardReevaluated(const MessageP<std::vector<EvaluatedCalibratedBoardEntry>>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        calibrationBoardReevaluated(msg);
        });
}

//
void CalibrationOperationController::camModelReevaluated(const MessageP<EvaluatedCalibratedCamera>& msg)
{
    UpdatePluginResults(msg.body().getPayload().assessments());

    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [pluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();
        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {

        }
        else
        {
            std::optional<CalibrationResult> calibrationResult = model_->getLastCalibrationResult();
            if (calibrationResult.has_value())
            {
                if (pluginId == wxString(CameraFOVCoverageCheck::ID.data()))
                    updateFovCoveragePlugin(calibrationResult->evaluatedCalibratedCamera());
                else
                    pluginRenderer_->render(pluginId.ToStdString(), calibrationResult->evaluatedCalibratedCamera());
            }
        }
    }
}

void CalibrationOperationController::onCamModelReevaluated(const MessageP<EvaluatedCalibratedCamera>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        camModelReevaluated(msg);
        });
}
