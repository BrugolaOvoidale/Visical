#include "DetectionOperationController.hpp"
#include <cinttypes>
#include <wx/app.h>
#include <ImageConverter.hpp>
#include <camera_manager/CameraManager.hpp>
#include <camera_manager/CameraManagerMessages.hpp>
#include <camera/ICameraMessages.hpp>
#include <calibration/Board.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/BoardsFOVCoverageCheck/BoardsFOVCoverageCheck.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryDTO.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/FOVCoverageCheckPanel.hpp>
#include <mvc/controller/Settings.hpp>
#include <mvc/controller/UiTickProxy.hpp>
#include <mvc/controller/detection_calibration/common/EvaluationController.hpp>
#include <mvc/controller/detection_calibration/common/PluginRenderer.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include "DetectionDatasetController.hpp"
#include "DetectionOperationSettings.hpp"
#include "DetectionResultView.hpp"
#include "DetectionViewState.hpp"


static const wxString SNAP_TAG{ "SNAP" };
static const wxString LIVE_TAG{ "LIVE" };
static const wxString METADATA_IMAGE_TIMESTAMP{ "Image timestamp" };

static wxString FormatTimePoint(std::chrono::system_clock::time_point tp)
{
    auto s = time_point_cast<std::chrono::seconds>(tp);
    auto ms = duration_cast<std::chrono::milliseconds>(tp - s).count();

    wxDateTime dt((time_t)std::chrono::system_clock::to_time_t(s));

    return wxString::Format("%s.%03lld",
        dt.FormatISOCombined(' '),
        ms
    );
}

///////////////////////////////////////////////////////////////////////

DetectionOperationController::DetectionOperationController(
    DetectionOperation* view,
	const std::shared_ptr<DetectionModel>& model,
    const std::shared_ptr<CameraManager>& cameraManager,
    const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

	if (!cameraManager)
		throw std::invalid_argument("cameraManager is nullptr");

	view_ = view;

	model_ = model;

    cameraManager_ = cameraManager;

	init();
}

DetectionOperationController::~DetectionOperationController() = default;

///////////////////////////////////////////////////////////////////

void DetectionOperationController::loadSettings()
{
    datasetController_->loadSettings();

    TaskResultP<DetectionOperationSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.getLogs());

    if (!loadRes.isSuccess())
        return;

    const DetectionOperationSettings::DTO& data = loadRes.getPayload();

    view_->GetCamerasPanel()->DrawBoard(data.drawBoard);
    view_->GetCamerasPanel()->DrawMarks(data.drawMarks);
    view_->GetCamerasPanel()->DrawWCS(data.drawWCS);

    evaluationController_->loadSettings();
}

void DetectionOperationController::saveSettings()
{
    datasetController_->saveSettings();

    DetectionOperationSettings::DTO data;
    data.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    data.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    data.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.getLogs());

    evaluationController_->saveSettings();
}

///////////////////////////////////////////////////////////////////

void DetectionOperationController::init()
{
    // UI throttle timer
    uiTickProxy_ = std::make_unique<UiTickProxy>(
        [this]() { OnUiTick(); }
    );

	settings_ = std::make_unique<DetectionOperationSettings>("detection");

    utility_ = std::make_unique<DetectionOperationUtility>();

    viewState_ = std::make_unique<DetectionViewState>();

    pluginRenderer_ = std::make_unique<PluginRenderer>(view_->GetCamerasPanel());

	view_->GetCamerasPanel()->AddImageDisplay(view_->GetCamerasPanel()->GetSelectedCamera());

	datasetController_ = std::make_unique<DetectionDatasetController>(
		view_->GetDatasetPanel(),
		model_,
		getLogger()
	);

	evaluationController_ = std::make_unique<EvaluationController>(
		view_->GetEvaluationPanel(),
		std::static_pointer_cast<DatasetEvaluationEngine>(model_),
        "detection",
        "detection_settings.json",
		getLogger()
	);

	loadSettings();

	// View Events
	view_->Bind(GUI_LOAD_IMAGE, &DetectionOperationController::OnLoadImage, this);
	view_->Bind(GUI_CAMERA_CHANGED, &DetectionOperationController::OnCameraChanged, this);
	view_->Bind(GUI_SNAP_CAMERA, &DetectionOperationController::OnSnap, this);
	view_->Bind(GUI_LIVE_CAMERA, &DetectionOperationController::OnLive, this);
	view_->Bind(GUI_STOP_SESSION, &DetectionOperationController::OnStopSession, this);
    view_->Bind(GUI_ENTRY_CLICK, &DetectionOperationController::OnSelectBoard, this);
    view_->Bind(GUI_DET_REMOVE_ALL_BOARDS, &DetectionOperationController::OnRemoveAllBoards, this);
	view_->Bind(GUI_DET_REMOVE_BOARD, &DetectionOperationController::OnRemoveBoard, this);
	view_->Bind(GUI_DRAW_OPTION_CHANGED, &DetectionOperationController::OnDrawOptionChanged, this);
	view_->Bind(GUI_ENTRY_SHOW_DEB_RESULT, &DetectionOperationController::OnShowPerBoardDebugResult, this);
	view_->Bind(GUI_SEQUENCE_SHOW_DEB_RESULT, &DetectionOperationController::OnShowPerSequenceDebugResult, this);

    // Model messages
    model_->subscribe(MSG_BOARD_FROM_IMAGE, &DetectionOperationController::onBoardDetectionFromImage, this);
    model_->subscribe(MSG_BOARD_FROM_SNAP, &DetectionOperationController::onBoardDetectionFromSnap, this);
    model_->subscribe(MSG_BOARD_FROM_LIVE, &DetectionOperationController::onBoardFromLive, this);
    model_->subscribe(MSG_BOARD_REDETECTION, &DetectionOperationController::onBoardReDetection, this);
    model_->subscribe(MSG_BOARD_REEVALUATION, &DetectionOperationController::onBoardReEvaluation, this);
    model_->subscribe(MSG_BOARD_STORED, &DetectionOperationController::onBoardStored, this);
    model_->subscribe(MSG_BOARD_UPDATE, &DetectionOperationController::onBoardUpdate, this);
    model_->subscribe(MSG_BOARD_SEQUENCE_REEVALUATED, &DetectionOperationController::onBoardSequenceReEvaluated, this);
    model_->subscribe(MSG_SESSION_CLEARED, &DetectionOperationController::onSessionCleared, this);
}

void DetectionOperationController::shutdownImpl()
{
    model_->unsubscribe(MSG_BOARD_FROM_IMAGE, &DetectionOperationController::onBoardDetectionFromImage, this);
    model_->unsubscribe(MSG_BOARD_FROM_SNAP, &DetectionOperationController::onBoardDetectionFromSnap, this);
    model_->unsubscribe(MSG_BOARD_FROM_LIVE, &DetectionOperationController::onBoardFromLive, this);
    model_->unsubscribe(MSG_BOARD_REDETECTION, &DetectionOperationController::onBoardReDetection, this);
    model_->unsubscribe(MSG_BOARD_REEVALUATION, &DetectionOperationController::onBoardReEvaluation, this);
    model_->unsubscribe(MSG_BOARD_STORED, &DetectionOperationController::onBoardStored, this);
    model_->unsubscribe(MSG_BOARD_UPDATE, &DetectionOperationController::onBoardUpdate, this);
    model_->unsubscribe(MSG_BOARD_SEQUENCE_REEVALUATED, &DetectionOperationController::onBoardSequenceReEvaluated, this);
    model_->unsubscribe(MSG_SESSION_CLEARED, &DetectionOperationController::onSessionCleared, this);

    uiTickProxy_->Stop();

    evaluationController_->shutdown();

    datasetController_->shutdown();

    ClearSessionView();

    view_->SetUiState(DetectionOperation::UiState::IDLE);
}

void DetectionOperationController::OnUiTick()
{
    if (canIdle())
    {
        uiTickProxy_->Stop();
        view_->SetUiState(DetectionOperation::UiState::IDLE);
        return;
    }

    if (model_->isLiveSession())
    {
        std::shared_ptr<DetectionResult> liveDetRes = model_->getLatestLiveDetectionResult();

        if (liveDetRes)
        {
            cook({ DetectionMap::Id(0), liveDetRes });
        }
    }

    std::optional<DetectionOperationUtility::Mail> mail = utility_->takeHighPriority();
    if (!mail.has_value())
    {
        mail = utility_->takeLatest();
    }

    if (!mail.has_value())
        return;

    // Single Board
    const std::shared_ptr<DetectionResultView>& boardResView = mail->detectionResultView();

    if (boardResView)
    {
        const DetectionMap::Entry& storeRes = boardResView->boardResultEntry();
        const std::shared_ptr<DetectionResult>& boardRes = storeRes.second;
        const std::shared_ptr<EvaluatedBoard>& evalBoard = boardRes->evaluatedBoard();
        DetectionMap::Id storeId = storeRes.first;

        switch (boardRes->source())
        {
        case DetectionResult::Source::CAMERA_SNAPSHOT:
        case DetectionResult::Source::FILE:
        {
            UpdateBoard(storeId.get(), boardRes);

            break;
        }

        case DetectionResult::Source::CAMERA_LIVE:
            viewState_->SetCurrentLiveFrame(boardRes->id());

            break;
        }

        if (!view_->GetDatasetPanel()->IsEntrySelected())
            viewState_->SetCurrentRenderedBoard(boardRes->id());

        if (!view_->GetDatasetPanel()->IsEntrySelected() || view_->GetDatasetPanel()->GetSelectedEntry().value() == storeId.get())
        {
            view_->GetCamerasPanel()->GetImageDisplay(GetCurrentCamera())->SetImage(boardResView->wxBoardImage());

            UpdatePluginResults(evalBoard->assessments());
        }
    }

    // Board sequence
    const std::shared_ptr<EvaluatedBoardSequence>& boardSeqRes = mail->evaluatedSequence();

    if (boardSeqRes)
    {
        UpdatePluginResults(boardSeqRes->assessments());
    }


    // If the "Show plugin debug" is checked, we want to render it
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [wxPluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();
        const std::string pluginId = wxPluginId.ToStdString();

        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {
            const std::shared_ptr<DetectionResultView>& entryResView = mail->detectionResultView();
            // Per-entry
            if (entryResView)
            {
                std::shared_ptr<DetectionResult> detRes = entryResView->boardResultEntry().second;

                pluginRenderer_->render(pluginId, detRes->evaluatedBoard());
            }
        }
        else
        {
            const std::shared_ptr<EvaluatedBoardSequence>& evalSequence = mail->evaluatedSequence();

            if (pluginId == BoardsFOVCoverageCheck::ID)
                updateFovCoveragePlugin(evalSequence);
            else if (evalSequence)
                pluginRenderer_->render(pluginId, evalSequence);
        }
    }
}

void DetectionOperationController::addDetectionTask()
{
    ++tasks_;

    requestStartTimer();
}

void DetectionOperationController::completeDetectionTask()
{
    if (tasks_.load() > 0)
        --tasks_;
}

void DetectionOperationController::requestStartTimer()
{
    if (!uiTickProxy_->IsRunning())
        uiTickProxy_->Start(15); // 15ms -> ~60 FPS UI
}

bool DetectionOperationController::canIdle()
{
    // Drain tasks and high priority before stopping timer
    return  tasks_.load() == 0 &&
        utility_->getRunningCookTasks() <= 0 &&
        utility_->highPriorityEmpty();
}

void DetectionOperationController::UpdateBoard(
    std::uint32_t id,
    const std::shared_ptr<DetectionResult>& boardRes)
{
    if (id == 0)
        return;

    wxString src;
    switch (boardRes->source())
    {
        case DetectionResult::Source::FILE:
            src = std::static_pointer_cast<DetectionResultFile>(boardRes)->imagePath();

            break;

        case DetectionResult::Source::CAMERA_SNAPSHOT:
            src = SNAP_TAG;

            break;

        case DetectionResult::Source::CAMERA_LIVE:
            src = LIVE_TAG;

            break;

        default:
            src = "UNDEFINED";

            break;
    }

    DatasetEntryDTO::Status err;
    switch (boardRes->evaluatedBoard()->object()->errorCode())
    {
    case Board::ErrorCode::NONE:
        err = DatasetEntryDTO::Status::DETECTED;

        break;

    case Board::ErrorCode::NOT_DETECTED:
        err = DatasetEntryDTO::Status::NOT_DETECTED;

        break;

    case Board::ErrorCode::POSE_NOT_SOLVED:
        err = DatasetEntryDTO::Status::POSE_NOT_SOLVED;

        break;
    }

    DatasetEntryDTO::EvaluationStatus evalStatus;
    switch (boardRes->evaluatedBoard()->status())
    {
    case EvaluatedBoard::Status::NOT_EVALUATED:
        evalStatus = DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED;

        break;

    case EvaluatedBoard::Status::GOOD:
        evalStatus = DatasetEntryDTO::EvaluationStatus::GOOD;

        break;

    case EvaluatedBoard::Status::HAS_ISSUES:
        evalStatus = DatasetEntryDTO::EvaluationStatus::HAS_ISSUES;

        break;
    }


    const wxString timestampValue = FormatTimePoint(boardRes->evaluatedBoard()->object()->image().systemTimepoint());

    std::unordered_map<wxString, wxString> metadata;
    metadata.emplace(METADATA_IMAGE_TIMESTAMP, timestampValue);

    DatasetEntryDTO entryDTO(
        id,
        src,
        err,
        evalStatus,
        std::move(metadata)
    );

    const bool updateSuccess = view_->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        view_->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void DetectionOperationController::UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults)
{
    for (const auto& r : pluginResults)
    {
        view_->GetEvaluationPanel()->UpdatePluginResult(r);
    }
}

wxString DetectionOperationController::GetCurrentCamera() const
{
    return view_->GetCamerasPanel()->GetSelectedCamera();
}

void DetectionOperationController::cook(const DetectionMap::Entry& boardRes)
{
    utility_->cook(boardRes, getDrawOptions());
}

BoardRenderer::DrawOptions DetectionOperationController::getDrawOptions() const
{
    BoardRenderer::DrawOptions drawOptions;
    drawOptions.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    drawOptions.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    drawOptions.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    return drawOptions;
}

std::optional<CvImage> DetectionOperationController::getCurrentImage() const
{
    std::optional<CvImage> currImg;
    const std::optional<DetectionResult::Id> currId = viewState_->GetCurrentRenderedBoard();
    if (currId.has_value())
    {
        std::shared_ptr<DetectionResult> detRes = model_->detections().find(currId.value()).value_or(
            model_->getLiveDetectionResult(currId.value()).value_or(nullptr)
        );
        if (detRes)
        {
            currImg = detRes->evaluatedBoard()->object()->image();
        }
    }

    return currImg;
}

void DetectionOperationController::updateFovCoveragePlugin(const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence) const
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedSequence ?
        evaluatedSequence->assessments() :
        std::vector<std::shared_ptr<PluginResult>>{};

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == BoardsFOVCoverageCheck::ID; }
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
    else if (evaluatedSequence)
    {
        const std::vector<std::shared_ptr<Board>>& boards = evaluatedSequence->object();
        if (!boards.empty())
            fullImageToUse = std::make_unique<CvImage>(boards.back()->image());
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
void DetectionOperationController::SelectEntry(const DatasetEntryEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();

    if (!view_->GetDatasetPanel()->IsEntrySelected())
    {
        camPanel->GetImageDisplay(GetCurrentCamera())->ClearDisplay();

        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        viewState_->UnsetCurrentRenderedBoard();

        return;
    }

    const std::uint32_t boardId = event.GetEntryId();

    std::shared_ptr<DetectionResult> boardRes;
    try
    {
        boardRes = model_->detections().at(DetectionMap::Id(boardId));
    }
    catch (...)
    {
        updateLogs(
            Log("Board id " + wxString::Format("%" PRIu32, boardId) + " does not exists")
        );

        return;
    }

    const std::shared_ptr<EvaluatedBoard>& evalBoard = boardRes->evaluatedBoard();

    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [wxPluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();

        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {
            pluginRenderer_->render(wxPluginId.ToStdString(), evalBoard);
        }
    }

    camPanel->GetImageDisplay(GetCurrentCamera())->SetImage(
        ImageConverter::toWx(BoardRenderer::render(*evalBoard->object(), getDrawOptions()))
    );

    UpdatePluginResults(evalBoard->assessments());

    viewState_->SetCurrentRenderedBoard(boardRes->id());
}

void DetectionOperationController::OnSelectBoard(const DatasetEntryEvent& event)
{
    SelectEntry(event);
}

//
void DetectionOperationController::LoadImg()
{
	const DetectionModel::SessionType sessionType = model_->sessionType();

	if (sessionType != DetectionModel::SessionType::NONE && sessionType != DetectionModel::SessionType::FILE)
	{
		if (!view_->AskYesNo("Starting a new session with a different type will clear all detection results.\nAre you sure?"))
		{
			return;
		}
	}

    std::optional<wxArrayString> paths = view_->OpenFilesDialog(
        "Load Image",
		"Image files "
        "(*.ima;*.tif;*.tiff;*.gif;*.bmp;*.jpg;*.jpeg;*.jp2;*.jxr;*.png;*.pcx;*.ras;*.xwd;*.pbm;*.pnm;*.pgm;*.ppm)|"
        "*.ima;*.tif;*.tiff;*.gif;*.bmp;*.jpg;*.jpeg;*.jp2;*.jxr;*.png;*.pcx;*.ras;*.xwd;*.pbm;*.pnm;*.pgm;*.ppm"
   );

	if (!paths.has_value())
		return;

    if (paths->empty())
        return;

	std::vector<std::string> tmp;
	tmp.reserve(paths->size());
	for (const auto& path : paths.value())
	{
		tmp.push_back(path.ToStdString());
	}

	view_->SetUiState(DetectionOperation::UiState::BOARD_FROM_FILE);

	TaskEnqueueResult res = model_->startFileSession(
        view_->GetCamerasPanel()->GetSelectedCamera().ToStdString(),
        tmp
    );

	if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
	{
		view_->SetUiState(DetectionOperation::UiState::IDLE);
	}
}

void DetectionOperationController::OnLoadImage(const wxCommandEvent& event)
{
	LoadImg();
}

//
void DetectionOperationController::CameraChanged()
{
    const std::optional<std::string> oldCameraId = model_->getWorkingCameraId();
    const wxString newCameraId = view_->GetCamerasPanel()->GetSelectedCamera();

    if (oldCameraId.has_value())
    {
        if (newCameraId == oldCameraId)
            return;

        const bool answer = view_->AskYesNo(
            "Changing camera will end current session, thus clearing all its data. "
            "Are you sure?"
        );

        if (answer)
        {
            view_->GetCamerasPanel()->RemoveAllImageDisplay();
            view_->GetCamerasPanel()->AddImageDisplay(newCameraId);
            view_->GetCamerasPanel()->UseImageDisplay(newCameraId);

            model_->endSession();
        }
        else
        {
            view_->GetCamerasPanel()->SelectCamera(oldCameraId.value());
        }
    }
    else
    {
        view_->GetCamerasPanel()->RemoveAllImageDisplay();
        view_->GetCamerasPanel()->AddImageDisplay(newCameraId);
        view_->GetCamerasPanel()->UseImageDisplay(newCameraId);
    }
}

void DetectionOperationController::OnCameraChanged(const wxCommandEvent& event)
{
    CameraChanged();
}

//
void DetectionOperationController::Snap()
{
    const wxString wxCameraID = view_->GetCamerasPanel()->GetSelectedCamera();

    if (wxCameraID.IsEmpty()) return;

    // TODO: there is a difference between 'is live on' and 'is trying to live grab' !!!
    if (model_->isSessionOn() && model_->isLiveSession())
    {
        std::optional<DetectionResult::Id> opt_boardResId = viewState_->GetCurrentLiveFrame();
        if (opt_boardResId.has_value())
        {
            DetectionResult::Id resId = opt_boardResId.value();

            std::optional<DetectionMap::Id> promotedBoardId = model_->promoteToSnapshot(resId);
            if (!promotedBoardId.has_value())
            {
                updateLogs(Log("Board result " + wxString::Format("%" PRIu64, resId.get()) + " is no more in Model"));

                return;
            }

            std::shared_ptr<DetectionResult> boardRes;
            try
            {
                boardRes = model_->detections().at(resId);
            }
            catch (...)
            {
                updateLogs(
                    Log("Board id " + wxString::Format("%" PRIu64, resId.get()) + " does not exists")
                );

                return;
            }

            UpdateBoard(promotedBoardId.value().get(), boardRes);

            viewState_->UnsetCurrentLiveFrame();
        }

        return;
    }

    const DetectionModel::SessionType sessionType = model_->sessionType();

    if (sessionType != DetectionModel::SessionType::NONE && sessionType != DetectionModel::SessionType::CAMERA)
    {
        if (!view_->AskYesNo("Starting a new session with a different type will clear all detection results.\nAre you sure?"))
        {
            return;
        }
    }

    view_->SetUiState(DetectionOperation::UiState::BUSY);

    TaskEnqueueResult res = model_->startCameraSession(wxCameraID.ToStdString(), true);

    updateLogs(res.getLogs());

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        view_->SetUiState(DetectionOperation::UiState::IDLE);
    }
}

void DetectionOperationController::OnSnap(const wxCommandEvent& event)
{
    Snap();
}

//
void DetectionOperationController::Live()
{
    const wxString wxCameraID = view_->GetCamerasPanel()->GetSelectedCamera();

    if (wxCameraID.IsEmpty()) return;

    TaskEnqueueResult res;
    if (!model_->isSessionOn())
    {
        view_->SetUiState(DetectionOperation::UiState::START_LIVE);

        const DetectionModel::SessionType sessionType = model_->sessionType();

        if (sessionType != DetectionModel::SessionType::NONE && sessionType != DetectionModel::SessionType::CAMERA)
        {
            if (!view_->AskYesNo("Starting a new session with a different type will clear all detection results.\nAre you sure?"))
            {
                view_->SetUiState(DetectionOperation::UiState::IDLE);

                return;
            }
        }


        res = model_->startCameraSession(wxCameraID.ToStdString());

        if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
            view_->SetUiState(DetectionOperation::UiState::IDLE);
    }
    else
    {
        view_->SetUiState(DetectionOperation::UiState::STOP_LIVE);

        res = model_->stopSession();

        if (res.getStatus() == TaskEnqueueResult::Status::ALREADY_DONE)
            view_->SetUiState(DetectionOperation::UiState::IDLE);
    }

    updateLogs(res.getLogs());
}

void DetectionOperationController::OnLive(const wxCommandEvent& event)
{
    Live();
}

//
void DetectionOperationController::StopSession()
{
    TaskEnqueueResult stopRes = model_->stopSession();

    updateLogs(stopRes.takeLogs());
}

void DetectionOperationController::OnStopSession(const wxCommandEvent& event)
{
    StopSession();
}

//
void DetectionOperationController::RemoveEntry(const DatasetEntryEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();
    const std::uint32_t boardId = event.GetEntryId();

    view_->GetDatasetPanel()->RemoveEntry(boardId);

    DetectionMap::Id resId(boardId);

    std::optional<DetectionMap::Id> newIdx = model_->removeDetectionResults(resId);

    if (!newIdx.has_value())
    {
        camPanel->GetImageDisplay(GetCurrentCamera())->ClearDisplay();
        view_->GetDatasetPanel()->UnselectEntry();
        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        viewState_->UnsetCurrentRenderedBoard();


        updateLogs(Log("Board id " + wxString::Format("%" PRIu64, boardId) + wxString(" doesn't exists in Model")));
        return;
    }

    DetectionMap::Id newIdx_value = newIdx.value();
    if (newIdx_value > DetectionMap::Id(0))
    {
        std::shared_ptr<DetectionResult> boardRes = model_->detections().at(newIdx_value);
        const std::shared_ptr<EvaluatedBoard>& evalBoard = boardRes->evaluatedBoard();
        const std::shared_ptr<Board>& board = evalBoard->object();

        // If the "Show plugin debug" is checked and the plugin is a Per-board plugin, we want to render it
        // Removing a board will trigger a sequence revaluation in the Model,
        // so plugin debugs per-sequence will be updated, and 'OnUiTick()' will take care of the rendering,
        // hence here we only need to check if pluginLocation is Per-board
        if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        {
            const auto [wxPluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();

            pluginRenderer_->render(wxPluginId.ToStdString(), evalBoard);
        }

        camPanel->GetImageDisplay(GetCurrentCamera())->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*board, getDrawOptions()))
        );

        UpdatePluginResults(evalBoard->assessments());

        view_->GetDatasetPanel()->SelectEntry(newIdx_value.get());

        viewState_->SetCurrentRenderedBoard(boardRes->id());
    }
    else
    {
        view_->GetCamerasPanel()->GetImageDisplay(GetCurrentCamera())->ClearDisplay();
        view_->GetDatasetPanel()->UnselectEntry();
        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        viewState_->UnsetCurrentRenderedBoard();
    }
}

void DetectionOperationController::OnRemoveBoard(DatasetEntryEvent& event)
{
    RemoveEntry(event);
}

//
void DetectionOperationController::ClearSessionView()
{
    view_->GetDatasetPanel()->RemoveAllEntries();
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
    viewState_->UnsetCurrentRenderedBoard();
    viewState_->UnsetCurrentLiveFrame();

    CamerasPanel* camPanel = view_->GetCamerasPanel();

    ImagePanel* imgPanel = camPanel->GetImageDisplay(GetCurrentCamera());
    if (imgPanel)
        imgPanel->ClearDisplay();

    camPanel->GetAuxiliaryPanel()->ClearData();
}

void DetectionOperationController::RemoveAllBoards()
{
    ClearSessionView();

    model_->removeAllDetectionsResults();
}

void DetectionOperationController::OnRemoveAllBoards(wxCommandEvent& event)
{
    RemoveAllBoards();
}

//
void DetectionOperationController::ShowPerBoardDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();
    std::optional<DetectionResult::Id> opt_boardResId = viewState_->GetCurrentRenderedBoard();

    // We do not want to display deb result if no board is rendered
    if (!opt_boardResId.has_value())
    {
        camPanel->GetImageDisplay(GetCurrentCamera())->ClearDisplay();
        return;
    }

    const DetectionResult::Id boardResId = opt_boardResId.value();
    const std::string pluginId = event.GetString().ToStdString();
    const bool isChecked = static_cast<bool>(event.GetInt());
    std::shared_ptr<DetectionResult> boardRes;

    try { boardRes = model_->detections().at(boardResId); } catch (...) { }

    if (!boardRes)
        boardRes = model_->getLiveDetectionResult(boardResId).value_or(nullptr);

    if (!boardRes)
        return;

    // Convert and display board deb result
    if (isChecked)
    {
        camPanel->UseAuxiliaryPanel();

        // Convert debug result
        pluginRenderer_->render(pluginId, boardRes->evaluatedBoard());
    }
    else
    {
        camPanel->UseImageDisplay();

        camPanel->GetImageDisplay(GetCurrentCamera())->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*boardRes->evaluatedBoard()->object(), getDrawOptions()))
        );
    }
}

void DetectionOperationController::OnShowPerBoardDebugResult(const wxCommandEvent& event)
{
    ShowPerBoardDebugResult(event);
}

//
void DetectionOperationController::ShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();
    const std::string pluginId = event.GetString().ToStdString();
    const bool isChecked = static_cast<bool>(event.GetInt());

    std::optional<DetectionResult::Id> opt_boardResId = viewState_->GetCurrentRenderedBoard();

    // Convert and display board sequence deb result
    if (isChecked)
    {
        camPanel->UseAuxiliaryPanel();

        // Convert debug result
        if (pluginId == BoardsFOVCoverageCheck::ID)
            updateFovCoveragePlugin(model_->getEvaluatedSequence());
        else
            pluginRenderer_->render(pluginId, model_->getEvaluatedSequence());
    }
    else
    {
        camPanel->UseImageDisplay();

        // No board to display if no rendered board
        if (!opt_boardResId.has_value())
        {
            camPanel->GetImageDisplay(GetCurrentCamera())->ClearDisplay();
        }
        else // ...fallback to displaying rendered board image
        {
            DetectionResult::Id boardResId(opt_boardResId.value());

            DetectionMap::Info detections = model_->detections();
            std::shared_ptr<DetectionResult> boardRes =
                detections.contains(boardResId) ?
                detections.at(boardResId) :
                model_->getLiveDetectionResult(boardResId).value_or(nullptr);

            if (boardRes)
            {
                camPanel->GetImageDisplay(GetCurrentCamera())->SetImage(
                    ImageConverter::toWx(BoardRenderer::render(*boardRes->evaluatedBoard()->object(), getDrawOptions()))
                );
            }
        }
    }
}

void DetectionOperationController::OnShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    ShowPerSequenceDebugResult(event);
}

//
void DetectionOperationController::DrawOptionsChanged() const
{
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        return;

    std::optional<DetectionResult::Id> opt_boardResId = viewState_->GetCurrentRenderedBoard();

    if (!opt_boardResId.has_value())
        return;

    DetectionResult::Id boardResId = opt_boardResId.value();

    std::shared_ptr<DetectionResult> boardRes;

    try { boardRes = model_->detections().at(boardResId); }
    catch (...) {}

    if (!boardRes)
        boardRes = model_->getLiveDetectionResult(boardResId).value_or(nullptr);

    if (boardRes)
    {
        view_->GetCamerasPanel()->GetImageDisplay(GetCurrentCamera())->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*boardRes->evaluatedBoard()->object(), getDrawOptions()))
        );
    }
}

void DetectionOperationController::OnDrawOptionChanged(wxCommandEvent& event)
{
    DrawOptionsChanged();
}

//
void DetectionOperationController::boardDetectionFromImage(const MessageTask& message)
{
    switch (message.body().status())
	{
	case MessageTaskBody::TaskStatus::REJECTED:
		if (!uiTickProxy_->IsRunning() && canIdle())
		{
			view_->SetUiState(DetectionOperation::UiState::IDLE);
		}

		break;

	case MessageTaskBody::TaskStatus::PENDING:
		break;

	case MessageTaskBody::TaskStatus::STARTED:
		view_->SetUiState(DetectionOperation::UiState::BOARD_FROM_FILE);

		addDetectionTask();

		break;

	case MessageTaskBody::TaskStatus::SUCCESS:
	case MessageTaskBody::TaskStatus::FAIL:
		completeDetectionTask();

		if (!uiTickProxy_->IsRunning() && canIdle())
		{
			view_->SetUiState(DetectionOperation::UiState::IDLE);
		}

		break;
	}
}

void DetectionOperationController::onBoardDetectionFromImage(const MessageTask& message)
{
	wxTheApp->CallAfter([this, message]() {
		boardDetectionFromImage(message);
		});

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardDetectionFromSnap(const MessageTask& message)
{
    switch (message.body().status())
    {
    case MessageTaskBody::TaskStatus::REJECTED:
        if (!uiTickProxy_->IsRunning() && canIdle())
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        break;

    case MessageTaskBody::TaskStatus::PENDING:
        break;

    case MessageTaskBody::TaskStatus::STARTED:
        view_->SetUiState(DetectionOperation::UiState::BUSY);    // TODO -> ::BoardFromSnap

        addDetectionTask();

        break;

    case MessageTaskBody::TaskStatus::SUCCESS:
    case MessageTaskBody::TaskStatus::FAIL:
        completeDetectionTask();

        if (!uiTickProxy_->IsRunning() && canIdle())
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        break;
    }
}

void DetectionOperationController::onBoardDetectionFromSnap(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardDetectionFromSnap(message);
        });

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardStored(const MessageP<DetectionMap::Entry>& message)
{
	const DetectionMap::Entry& payload = message.body().getPayload();

	// If a board is stored during a live session, it means it came from
	// AutoCapture feature, so we avoid 'cooking' (and later rendering on OnUiTick),
	// to prevent flickering with Live frames
	if (model_->isSessionOn() && model_->isLiveSession())
		UpdateBoard(payload.first.get(), payload.second);
	else
        cook(payload);
}

void DetectionOperationController::onBoardStored(const MessageP<DetectionMap::Entry>& message)
{
	wxTheApp->CallAfter([this, message]() {
		boardStored(message);
		});

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardFromLive(const MessageTask& message)
{
    switch (message.body().status())
    {
    case MessageTaskBody::TaskStatus::REJECTED:
        if (!uiTickProxy_->IsRunning() && canIdle())
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        break;

    case MessageTaskBody::TaskStatus::PENDING:
        break;

    case MessageTaskBody::TaskStatus::STARTED:
        view_->SetUiState(DetectionOperation::UiState::LIVE);

        addDetectionTask();

        break;

    case MessageTaskBody::TaskStatus::SUCCESS:
    case MessageTaskBody::TaskStatus::FAIL:
        completeDetectionTask();

        if (!uiTickProxy_->IsRunning() && canIdle())
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        viewState_->UnsetCurrentLiveFrame();

        break;
    }
}

void DetectionOperationController::onBoardFromLive(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardFromLive(message);
        });

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardReDetection(const MessageTask& message)
{
    switch (message.body().status())
    {
    case MessageTaskBody::TaskStatus::REJECTED:
    case MessageTaskBody::TaskStatus::PENDING:
        break;

    case MessageTaskBody::TaskStatus::STARTED:
        if (view_->GetUiState() == DetectionOperation::UiState::IDLE)
            view_->SetUiState(DetectionOperation::UiState::BOARD_UPDATE);

        addDetectionTask();

        break;

    case MessageTaskBody::TaskStatus::SUCCESS:
    case MessageTaskBody::TaskStatus::FAIL:
        completeDetectionTask();

        if (!uiTickProxy_->IsRunning() && canIdle() && view_->GetUiState() == DetectionOperation::UiState::BOARD_UPDATE)
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        break;
    }
}

void DetectionOperationController::onBoardReDetection(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardReDetection(message);
        });

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardReEvaluation(const MessageTask& message)
{
    switch (message.body().status())
    {
    case MessageTaskBody::TaskStatus::REJECTED:
    case MessageTaskBody::TaskStatus::PENDING:
        break;

    case MessageTaskBody::TaskStatus::STARTED:
        if (view_->GetUiState() == DetectionOperation::UiState::IDLE)
            view_->SetUiState(DetectionOperation::UiState::BOARD_REEVALUATE);

        addDetectionTask();

        break;

    case MessageTaskBody::TaskStatus::SUCCESS:
    case MessageTaskBody::TaskStatus::FAIL:
        completeDetectionTask();

        if (!uiTickProxy_->IsRunning() && canIdle() && view_->GetUiState() == DetectionOperation::UiState::BOARD_REEVALUATE)
        {
            view_->SetUiState(DetectionOperation::UiState::IDLE);
        }

        break;
    }
}

void DetectionOperationController::onBoardReEvaluation(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardReEvaluation(message);
        });

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardUpdate(const MessageP<DetectionMap::Entry>& message)
{
    cook(message.body().getPayload());
}

void DetectionOperationController::onBoardUpdate(const MessageP<DetectionMap::Entry>& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardUpdate(message);
        });

    updateLogsMessage(message);
}

//
void DetectionOperationController::boardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message)
{
	if (view_->GetUiState() == DetectionOperation::UiState::IDLE)
		view_->SetUiState(DetectionOperation::UiState::SEQUENCE_REEVALUATE);

	requestStartTimer();

	utility_->cook(message.body().getPayload());
}

void DetectionOperationController::onBoardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message)
{
	wxTheApp->CallAfter([this, message]() {
		boardSequenceReEvaluated(message);
		});

    updateLogsMessage(message);
}

void DetectionOperationController::onSessionCleared(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        ClearSessionView();
        });

    updateLogsMessage(message);
}
