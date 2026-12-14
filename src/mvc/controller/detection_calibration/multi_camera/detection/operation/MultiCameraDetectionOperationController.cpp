#include "MultiCameraDetectionOperationController.hpp"
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModelMessages.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/controller/UiTickProxy.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/operation/DetectionOperationSettings.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/operation/DetectionOperationUtility.hpp>
#include <mvc/controller/detection_calibration/multi_camera/detection/operation/MultiCameraDetectionDatasetController.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include "MonocularDetectionViewMode.hpp"
#include "MultiCameraDetectionViewMode.hpp"
#include "MultiCameraEvaluationController.hpp"
#include "MultiCameraDetectionViewState.hpp"


MultiCameraDetectionOperationController::MultiCameraDetectionOperationController(
    DetectionOperation* view,
    const std::shared_ptr<MultiCameraDetectionModel>& model,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    if (!model)
        throw std::invalid_argument("model is nullptr");

    model_ = model;

    view_ = view;

    init(rig);
}

MultiCameraDetectionOperationController::~MultiCameraDetectionOperationController() = default;

/////////////////////////////////////////////////////

void MultiCameraDetectionOperationController::RefreshUI()
{
    view_->GetDatasetPanel()->RemoveAllEntries();

    DetectionViewModeBase::ClearAllCameraDisplays(view_->GetCamerasPanel());

    const std::string currentCameraId = view_->GetCamerasPanel()->GetSelectedCamera().ToStdString();
    std::optional<DetectionModelProxy> detector = model_->getDetector(currentCameraId);

    if (!detector.has_value())
    {
        updateLogs("Detector " + currentCameraId + " does not exists");

        return;
    }

    std::shared_ptr<IDetectionViewMode> currentMode = mode();

    // Per-camera sequence re-evaluation only matters while a single camera is displayed
    // TODO: this subscribes again on every refresh and never unsubscribes the previously selected camera's detector
    if (currentMode->ListensToPerCameraSequences())
        detector->messageDispatcher().subscribe(MSG_BOARD_SEQUENCE_REEVALUATED, &MultiCameraDetectionOperationController::onBoardSequenceReEvaluated, this);
    else
        detector->messageDispatcher().unsubscribe(MSG_BOARD_SEQUENCE_REEVALUATED, &MultiCameraDetectionOperationController::onBoardSequenceReEvaluated, this);

    currentMode->RefreshUI();
}

void MultiCameraDetectionOperationController::loadSettings()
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

void MultiCameraDetectionOperationController::saveSettings()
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

/////////////////////////////////////////////////////

void MultiCameraDetectionOperationController::init(const SharedObject<Rig>& rig)
{
    // UI throttle timer
    uiTickProxy_ = std::make_unique<UiTickProxy>(
        [this]() { OnUiTick(); }
    );

    settings_ = std::make_unique<DetectionOperationSettings>("multi_camera_detection");

    utility_ = std::make_unique<MultiCameraDetectionOperationUtility>();

    viewState_ = std::make_unique<MultiCameraDetectionViewState>();

    datasetController_ = std::make_unique<MultiCameraDetectionDatasetController>(
        view_->GetDatasetPanel(),
        model_,
        getLogger()
    );

    evaluationController_ = std::make_unique<MultiCameraEvaluationController>(
        view_,
        model_,
        getLogger()
    );

    DetectionViewModeBase::Context viewCtx{
        view_,
        model_,
        viewState_,
        utility_,
        rig
    };

    monocularMode_ = std::make_shared<MonocularDetectionViewMode>(viewCtx, getLogger());
    multiMode_ = std::make_shared<MultiCameraDetectionViewMode>(viewCtx, getLogger());

    // Model
    model_->subscribe(MSG_SET_FROM_IMAGES, &MultiCameraDetectionOperationController::onFrameSetFromImage, this);
    model_->subscribe(MSG_SET_FROM_LIVE, &MultiCameraDetectionOperationController::onFrameSetFromLive, this);
    model_->subscribe(MSG_FRAME_SET_STORED, &MultiCameraDetectionOperationController::onFrameSetStored, this);
    model_->subscribe(MSG_FRAME_SET_UPDATE, &MultiCameraDetectionOperationController::onFrameSetUpdate, this);
    model_->subscribe(MSG_FRAME_SET_UPDATED, &MultiCameraDetectionOperationController::onFrameSetUpdated, this);
    model_->subscribe(MSG_FRAME_SET_REMOVED, &MultiCameraDetectionOperationController::onFrameSetRemoved, this);
    model_->subscribe(MSG_FRAME_SET_SEQUENCE_REEVALUATED, &MultiCameraDetectionOperationController::onFrameSetSequenceReEvaluated, this);
    model_->subscribe(MSG_SESSION_CLEARED, &MultiCameraDetectionOperationController::onSessionCleared, this);


    // View
    view_->Bind(GUI_LOAD_IMAGE, &MultiCameraDetectionOperationController::OnLoadImage, this);
    view_->Bind(GUI_LIVE_CAMERA, &MultiCameraDetectionOperationController::OnLive, this);
    view_->Bind(GUI_SNAP_CAMERA, &MultiCameraDetectionOperationController::OnSnap, this);
    view_->Bind(GUI_STOP_SESSION, &MultiCameraDetectionOperationController::OnStopSession, this);
    view_->Bind(GUI_ENTRY_CLICK, &MultiCameraDetectionOperationController::OnSelectEntry, this);
    view_->Bind(GUI_DET_REMOVE_BOARD, &MultiCameraDetectionOperationController::OnRemoveEntry, this);
    view_->Bind(GUI_DET_REMOVE_ALL_BOARDS, &MultiCameraDetectionOperationController::OnRemoveAllEntries, this);
    view_->Bind(GUI_DRAW_OPTION_CHANGED, &MultiCameraDetectionOperationController::OnDrawOptionChanged, this);
    view_->Bind(GUI_CAMERA_CHANGED, &MultiCameraDetectionOperationController::OnCameraChanged, this);
    view_->Bind(GUI_SHOW_ALL_DISPLAY, &MultiCameraDetectionOperationController::OnShowAllDisplay, this);
    view_->Bind(GUI_ENTRY_SHOW_DEB_RESULT, &MultiCameraDetectionOperationController::OnShowPerEntryDebugResult, this);
    view_->Bind(GUI_SEQUENCE_SHOW_DEB_RESULT, &MultiCameraDetectionOperationController::OnShowPerSequenceDebugResult, this);

    loadSettings();
}

void MultiCameraDetectionOperationController::shutdownImpl()
{
    model_->unsubscribe(MSG_SET_FROM_IMAGES, &MultiCameraDetectionOperationController::onFrameSetFromImage, this);
    model_->unsubscribe(MSG_SET_FROM_LIVE, &MultiCameraDetectionOperationController::onFrameSetFromLive, this);
    model_->unsubscribe(MSG_FRAME_SET_STORED, &MultiCameraDetectionOperationController::onFrameSetStored, this);
    model_->unsubscribe(MSG_FRAME_SET_UPDATE, &MultiCameraDetectionOperationController::onFrameSetUpdate, this);
    model_->unsubscribe(MSG_FRAME_SET_UPDATED, &MultiCameraDetectionOperationController::onFrameSetUpdated, this);
    model_->unsubscribe(MSG_FRAME_SET_REMOVED, &MultiCameraDetectionOperationController::onFrameSetUpdated, this);
    model_->unsubscribe(MSG_FRAME_SET_SEQUENCE_REEVALUATED, &MultiCameraDetectionOperationController::onFrameSetSequenceReEvaluated, this);
    model_->unsubscribe(MSG_SESSION_CLEARED, &MultiCameraDetectionOperationController::onSessionCleared, this);

    uiTickProxy_->Stop();

    datasetController_->shutdown();

    evaluationController_->shutdown();

    monocularMode_->shutdown();

    multiMode_->shutdown();

    mode()->ClearSessionView();

    view_->SetUiState(DetectionOperation::UiState::IDLE);
}

void MultiCameraDetectionOperationController::addDetectionTask()
{
    ++tasks_;

    requestStartTimer();
}

void MultiCameraDetectionOperationController::completeDetectionTask()
{
    if (tasks_.load() > 0)
        --tasks_;
}

void MultiCameraDetectionOperationController::requestStartTimer()
{
    if (!uiTickProxy_->IsRunning())
        uiTickProxy_->Start(15); // 15ms -> ~60 FPS UI
}

bool MultiCameraDetectionOperationController::canIdle()
{
    // Drain tasks and high priority before stopping timer
    return tasks_.load() == 0 &&
        utility_->getRunningCookTasks() <= 0 &&
        utility_->highPriorityEmpty();
}

void MultiCameraDetectionOperationController::OnUiTick()
{
    try
    {
        if (canIdle())
        {
            uiTickProxy_->Stop();
            view_->SetUiState(DetectionOperation::UiState::IDLE);
            return;
        }

        if (model_->isLiveSession())
        {
            std::optional<std::shared_ptr<EvaluatedFrameSet>> liveDetRes = model_->getLatestLiveDetectionResult();

            if (liveDetRes.has_value())
            {
                cook({ EvaluatedFrameSetMap::Id(0), liveDetRes.value() });
            }
        }

        std::optional<MultiCameraDetectionOperationUtility::Mail> mail = utility_->takeHighPriority();
        if (!mail.has_value())
        {
            mail = utility_->takeLatest();
        }

        if (!mail.has_value())
            return;

        if (mail->detectionResultView())
            bool b = true;

        mode()->OnUiTick(mail.value());
    }
    catch (const std::exception& ex)
    {
        updateLogs({ std::string("OnUiTick -> ") + ex.what(), Log::Level::ERR });
    }
    catch (...)
    {
        updateLogs({"OnUiTick -> Unknown exception occurred", Log::Level::ERR});
    }
}

void MultiCameraDetectionOperationController::cook(const EvaluatedFrameSetMap::Entry& frameSetRes)
{
    utility_->cook(frameSetRes, getDrawOptions());
}

BoardRenderer::DrawOptions MultiCameraDetectionOperationController::getDrawOptions() const
{
    return DetectionViewModeBase::GetBoardDrawOptions(view_->GetCamerasPanel());
}

std::shared_ptr<IDetectionViewMode> MultiCameraDetectionOperationController::mode() const
{
    // The View's "show all" checkbox stays the single source of truth for the current mode
    if (view_->GetCamerasPanel()->IsShowAll())
        return multiMode_;

    return monocularMode_;
}

//
void MultiCameraDetectionOperationController::OnSelectEntry(const DatasetEntryEvent& event)
{
    mode()->SelectEntry(event.GetEntryId());
}

//
void MultiCameraDetectionOperationController::OnRemoveEntry(const DatasetEntryEvent& event)
{
    mode()->RemoveEntry(event.GetEntryId());
}

//
void MultiCameraDetectionOperationController::RemoveAllEntries()
{
    view_->GetDatasetPanel()->RemoveAllEntries();
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
    viewState_->UnsetCurrentRenderedId();

    mode()->RemoveAllEntries();
}

void MultiCameraDetectionOperationController::OnRemoveAllEntries(const wxCommandEvent& event)
{
    RemoveAllEntries();
}

//
void MultiCameraDetectionOperationController::LoadImg()
{
    const DetectionModel::SessionType sessionType = model_->sessionType();

    if (sessionType != DetectionModel::SessionType::NONE && sessionType != DetectionModel::SessionType::FILE)
    {
        if (!view_->AskYesNo("Starting a new session with a different type will clear all detection results.\nAre you sure?"))
        {
            return;
        }
    }

    Rig rig = model_->getRig();

    std::unordered_map<std::string, std::vector<std::string>> tmp;

    for (const auto& camId : rig.camerasIds())
    {
        std::optional<wxArrayString> wxPaths = view_->OpenFilesDialog(
            "Load Image for camera " + camId,
            "Image files (*.ima;*.tif;*.tiff;*.gif;*.bmp;*.jpg;*.jpeg;*.jp2;*.jxr;*.png;*.pcx;*.ras;*.xwd;*.pbm;*.pnm;*.pgm;*.ppm)|"
            "*.ima;*.tif;*.tiff;*.gif;*.bmp;*.jpg;*.jpeg;*.jp2;*.jxr;*.png;*.pcx;*.ras;*.xwd;*.pbm;*.pnm;*.pgm;*.ppm"
        );

        if (!wxPaths.has_value())
            return;

        if (wxPaths->IsEmpty())
            return;

        std::vector<std::string> paths;
        paths.reserve(wxPaths->size());
        for (const auto& path : wxPaths.value()) paths.push_back(path.ToStdString());

        tmp[camId] = std::move(paths);
    }

    view_->SetUiState(DetectionOperation::UiState::BOARD_FROM_FILE);

    TaskEnqueueResult res = model_->startFileSession(std::move(tmp));

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        view_->SetUiState(DetectionOperation::UiState::IDLE);
    }

    updateLogs(res.takeLogs());
}

void MultiCameraDetectionOperationController::OnLoadImage(const wxCommandEvent& event)
{
    LoadImg();
}

//
void MultiCameraDetectionOperationController::OnCameraChanged(wxCommandEvent& event)
{
    RefreshUI();

    event.Skip();
}

//
void MultiCameraDetectionOperationController::Live()
{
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


        res = model_->startCameraSession();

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

void MultiCameraDetectionOperationController::OnLive(const wxCommandEvent& event)
{
    Live();
}

//
void MultiCameraDetectionOperationController::Snap()
{
    // TODO: there is a difference between 'is live on' and 'is trying to live grab' !!!
    if (model_->isSessionOn() && model_->isLiveSession())
    {
        std::optional<std::uint64_t> opt_liveId = viewState_->GetCurrentLiveId();
        if (opt_liveId.has_value())
        {
            SyncedFrameSetMetadata::Id resId(opt_liveId.value());

            std::optional<EvaluatedFrameSetMap::Id> promotedId = model_->promoteToSnapshot(resId);
            if (!promotedId.has_value())
            {
                updateLogs(Log("Frame-set " + std::to_string(resId.get()) + " is no more in Model"));

                return;
            }

            mode()->UpdateEntry(model_->detections().at(resId));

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

    TaskEnqueueResult res = model_->startCameraSession(true);

    updateLogs(res.getLogs());

    if (res.getStatus() == TaskEnqueueResult::Status::REJECTED)
    {
        view_->SetUiState(DetectionOperation::UiState::IDLE);
    }
}

void MultiCameraDetectionOperationController::OnSnap(const wxCommandEvent& event)
{
    Snap();
}

//
void MultiCameraDetectionOperationController::StopSession()
{
    TaskEnqueueResult stopRes = model_->stopSession();

    updateLogs(stopRes.takeLogs());
}

void MultiCameraDetectionOperationController::OnStopSession(const wxCommandEvent& event)
{
    StopSession();
}

//
void MultiCameraDetectionOperationController::OnShowPerEntryDebugResult(const wxCommandEvent& event)
{
    mode()->ShowPerEntryDebugResult(event);
}

//
void MultiCameraDetectionOperationController::OnShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    mode()->ShowPerSequenceDebugResult(event);
}

//
void MultiCameraDetectionOperationController::DrawOptionsChanged() const
{
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        return;

    std::optional<std::uint64_t> opt_frameSetId = viewState_->GetCurrentRenderedId();

    if (!opt_frameSetId.has_value())
        return;

    FrameSetMetadata::Id frameSetId(opt_frameSetId.value());

    std::shared_ptr<EvaluatedFrameSet> evalFrameSet = model_->detections().find(frameSetId).value_or(
        model_->getLiveDetectionResult(frameSetId).value_or(nullptr)
    );

    if (evalFrameSet)
    {
        mode()->RedrawBoards(evalFrameSet);
    }
}

void MultiCameraDetectionOperationController::OnDrawOptionChanged(wxCommandEvent& event)
{
    DrawOptionsChanged();
}

//
void MultiCameraDetectionOperationController::OnShowAllDisplay(wxCommandEvent& event)
{
    RefreshUI();

    event.Skip();
}

//
void MultiCameraDetectionOperationController::frameSetFromImage(const MessageTask& message)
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

    updateLogsMessage(message);
}

void MultiCameraDetectionOperationController::onFrameSetFromImage(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetFromImage(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetFromLive(const MessageTask& message)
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

        break;
    }

    updateLogsMessage(message);
}

void MultiCameraDetectionOperationController::onFrameSetFromLive(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetFromLive(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetStored(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    cook(message.body().getPayload());

    updateLogsMessage(message);
}

void MultiCameraDetectionOperationController::onFrameSetStored(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetStored(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetUpdate(const MessageTask& message)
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

void MultiCameraDetectionOperationController::onFrameSetUpdate(const MessageTask& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetUpdate(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetUpdated(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    cook(message.body().getPayload());
}

void MultiCameraDetectionOperationController::onFrameSetUpdated(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetUpdated(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetRemoved(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    mode()->RemoveEntry(message.body().getPayload().first.get());
}

void MultiCameraDetectionOperationController::onFrameSetRemoved(const MessageP<EvaluatedFrameSetMap::Entry>& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetRemoved(message);
        });
}

//
void MultiCameraDetectionOperationController::frameSetSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedFrameSetSequence>>& message)
{
    if (view_->GetUiState() == DetectionOperation::UiState::IDLE)
        view_->SetUiState(DetectionOperation::UiState::SEQUENCE_REEVALUATE);

    requestStartTimer();

    utility_->cook(message.body().getPayload());

    updateLogsMessage(message);
}

void MultiCameraDetectionOperationController::onFrameSetSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedFrameSetSequence>>& message)
{
    wxTheApp->CallAfter([this, message]() {
        frameSetSequenceReEvaluated(message);
        });
}

//
void MultiCameraDetectionOperationController::boardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message)
{
    const SourceId srcId = message.sourceId();
    std::vector<DetectionModelProxy> detectors = model_->getAllDetectors();

    auto camIdIt = std::find_if(
        detectors.begin(), detectors.end(),
        [&srcId](const DetectionModelProxy& d) { return d.messageDispatcher().id() == srcId; }
    );

    if (camIdIt == detectors.end())
        return;

    std::optional<std::string> camId = camIdIt->cameraId();
    if (!camId.has_value())
        return;

    if (view_->GetUiState() == DetectionOperation::UiState::IDLE)
        view_->SetUiState(DetectionOperation::UiState::SEQUENCE_REEVALUATE);

    requestStartTimer();

    utility_->cook(camId.value(), message.body().getPayload());
}

void MultiCameraDetectionOperationController::onBoardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message)
{
    wxTheApp->CallAfter([this, message]() {
        boardSequenceReEvaluated(message);
        });

    updateLogsMessage(message);
}

//
void MultiCameraDetectionOperationController::onSessionCleared(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        view_->GetDatasetPanel()->RemoveAllEntries();
        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);
        viewState_->UnsetCurrentRenderedId();
        viewState_->UnsetCurrentLiveFrame();

        mode()->ClearSessionView();
        });

    updateLogsMessage(message);
}