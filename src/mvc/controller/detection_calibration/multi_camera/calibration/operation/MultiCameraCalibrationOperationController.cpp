#include "MultiCameraCalibrationOperationController.hpp"
#include <cinttypes>
#include <UtilityFunctions.hpp>
#include <wx/app.h>
#include <ImageConverter.hpp>
#include <calibration/Board.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationModel.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModelMessages.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationSummaryPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationSummaryPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationCamerasPanel.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationCamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/operation/CalibrationDatasetActions.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryDTO.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetEvents.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/RigScenePanel.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationOperation.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationCamerasPanel.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationCamerasPanelEvents.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationSummary.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationSummaryNotebook.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationSummaryPanel.hpp>
#include <mvc/controller/detection_calibration/common/PluginRenderer.hpp>
#include <mvc/controller/detection_calibration/monocular/calibration/operation/CalibrationOperationSettings.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>
#include <gui_elements/selection_toolbar/SelectionToolbarMessages.hpp>
#include "../../../common/EvaluationController.hpp"
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryWidgetList.hpp>


static const wxString EMPTY_VALUE{ "--.--" };

///////////////////////////////////////////////////////////////////

MultiCameraCalibrationOperationController::MultiCameraCalibrationOperationController(
	MultiCameraCalibrationOperation* view,
	const std::shared_ptr<MultiCameraCalibrationModel>& model,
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

MultiCameraCalibrationOperationController::~MultiCameraCalibrationOperationController() = default;

///////////////////////////////////////////////////////////////////

void MultiCameraCalibrationOperationController::setDataset(
    const std::vector<std::shared_ptr<DetectionFrameSetResult>>& sets,
    bool startCalibration)
{
    model_->setDataset(sets);

    view_->GetDatasetPanel()->RemoveAllEntries();

    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    view_->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

    view_->GetSummaryPanel()->ClearResult();

    UpdateEntries(model_->getWorkingDataset());

    if (startCalibration)
    {
        StartCalibration();
    }

    return;
}

void MultiCameraCalibrationOperationController::loadSettings()
{
    TaskResultP<CalibrationOperationSettings::DTO> loadRes = settings_->loadSettings();

    updateLogs(loadRes.getLogs());

    if (!loadRes.isSuccess())
        return;

    const CalibrationOperationSettings::DTO& data = loadRes.getPayload();

    view_->GetCamerasPanel()->DrawBoard(data.drawBoard);
    view_->GetCamerasPanel()->DrawMarks(data.drawMarks);
    view_->GetCamerasPanel()->DrawWCS(data.drawWCS);

    evaluationController_->loadSettings();
}

void MultiCameraCalibrationOperationController::saveSettings()
{
    CalibrationOperationSettings::DTO data;
    data.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    data.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    data.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    TaskResult saveRes = settings_->saveSettings(data);

    updateLogs(saveRes.getLogs());

    evaluationController_->saveSettings();
}

///////////////////////////////////////////////////////////////////

void MultiCameraCalibrationOperationController::init()
{
	settings_ = std::make_shared<CalibrationOperationSettings>(
		"multi_camera_calibration",
		"calibration_settings.json"
	);

    utility_ = std::make_unique<MultiCameraCalibrationOperationUtility>();

	evaluationController_ = std::make_unique<EvaluationController>(
		view_->GetEvaluationPanel(),
		std::static_pointer_cast<DatasetEvaluationEngine>(model_),
        "multi_camera_calibration",
		"calibration_settings.json",
		getLogger()
	);

    pluginRenderer_ = std::make_unique<PluginRenderer>(view_->GetCamerasPanel());

    view_->Layout();

    // View Events
    view_->Bind(GUI_START_CALIBRATION, &MultiCameraCalibrationOperationController::OnStartCalibration, this);
    view_->Bind(GUI_SAVE_CALIBRATION, &MultiCameraCalibrationOperationController::OnSaveCalibration, this);
    view_->Bind(GUI_ENTRY_CLICK, &MultiCameraCalibrationOperationController::OnSelectEntry, this);
    view_->Bind(GUI_SET_ACTIVE_ENTRY, &MultiCameraCalibrationOperationController::OnSetActiveEntry, this);
    view_->Bind(GUI_SEL_TOOLBAR_ACTION, &MultiCameraCalibrationOperationController::OnDatasetAction, this);
    view_->Bind(GUI_DRAW_OPTION_CHANGED, &MultiCameraCalibrationOperationController::OnDrawOptionChanged, this);
    view_->Bind(GUI_3D_RIG, &MultiCameraCalibrationOperationController::OnView3DRig, this);
    view_->Bind(GUI_SEQUENCE_SHOW_DEB_RESULT, &MultiCameraCalibrationOperationController::OnShowPerSequenceDebugResult, this);

    // Model messages
    model_->subscribe(MSG_CALIBRATE_RIG, &MultiCameraCalibrationOperationController::onRigCalibration, this);
    model_->subscribe(MSG_CALIB_FRAME_SET_REEVALUATION, &MultiCameraCalibrationOperationController::onFrameSetReevaluated, this);
    model_->subscribe(MSG_CALIB_RIG_REEVALUATION, &MultiCameraCalibrationOperationController::onRigReevaluated, this);
}

void MultiCameraCalibrationOperationController::shutdownImpl()
{
    model_->unsubscribe(MSG_CALIBRATE_RIG, &MultiCameraCalibrationOperationController::onRigCalibration, this);

    evaluationController_->shutdown();
}

void MultiCameraCalibrationOperationController::UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults)
{
    for (const auto& r : pluginResults)
    {
        view_->GetEvaluationPanel()->UpdatePluginResult(r);
    }
}

void MultiCameraCalibrationOperationController::UpdateEntry(const FrameSetMap::Entry& board)
{
    DatasetEntryDTO entryDTO(
        board.first.get(),
        wxEmptyString,
        DatasetEntryDTO::Status::NONE,
        DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED
    );

    const bool updateSuccess = view_->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        view_->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void MultiCameraCalibrationOperationController::UpdateEntries(const std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>>& boards)
{
    view_->Freeze();

    for (const auto& b : boards) UpdateEntry(b);

    view_->Thaw();
}

void MultiCameraCalibrationOperationController::UpdateEntry(const EvaluatedCalibratedFrameSetEntry& evalFrameSet)
{
    DatasetEntryDTO::EvaluationStatus evalStatus;
    switch (evalFrameSet.frameSet().status())
    {
    case EvaluatedCalibratedFrameSet::Status::NOT_EVALUATED:
        evalStatus = DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED;

        break;

    case EvaluatedCalibratedFrameSet::Status::GOOD:
        evalStatus = DatasetEntryDTO::EvaluationStatus::GOOD;

        break;

    case EvaluatedCalibratedFrameSet::Status::HAS_ISSUES:
        evalStatus = DatasetEntryDTO::EvaluationStatus::HAS_ISSUES;

        break;
    }

    wxString note = evalFrameSet.frameSet().object().isDropped() ?
        EMPTY_VALUE :
        wxString::Format("%.4f", evalFrameSet.frameSet().object().RMSerror());


    DatasetEntryDTO entryDTO(
        evalFrameSet.mapId().get(),
        wxString::Format("RMS error: %s", note),
        DatasetEntryDTO::Status::NONE,
        evalStatus
    );

    const bool updateSuccess = view_->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        view_->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void MultiCameraCalibrationOperationController::UpdateEntries(const std::vector<EvaluatedCalibratedFrameSetEntry>& evalCalibBoards)
{
    view_->Freeze();

    for (const auto& e : evalCalibBoards) UpdateEntry(e);

    view_->Thaw();
}

void MultiCameraCalibrationOperationController::UpdateAllImageDisplay(const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detSet)
{
    for (const auto& [camId, detRes] : detSet)
    {
        view_->GetCamerasPanel()->GetImageDisplay(camId)->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*detRes->evaluatedBoard()->object(), getDrawOptions()))
        );
    }
}

void MultiCameraCalibrationOperationController::UpdateCalibration(const MultiCameraCalibrationResult& calibrationResult)
{
    MultiCameraCalibrationSummary* summaryPanel = view_->GetSummaryPanel();

    const CalibratedRig& calibratedRig = calibrationResult.rig().object();

    summaryPanel->SetCalibrationError(calibratedRig.reprojectionError());

    const std::vector<std::string> camerasIds = calibrationResult.camerasIds();
    std::vector<wxString> wxCamerasIds;
    wxCamerasIds.reserve(camerasIds.size());

    for (const auto& id : camerasIds) wxCamerasIds.push_back(id);

    MultiCameraCalibrationSummaryNotebook* summaryNotebook = summaryPanel->GetSummaryNotebook();

    summaryNotebook->SetCameras(wxCamerasIds);

    for (size_t i = 0; i < camerasIds.size(); ++i)
    {
        const std::string& currCamId = camerasIds.at(i);
        const wxString& currWxCamId = wxCamerasIds.at(i);

        if (!calibrationResult.stringToCameraId().contains(currCamId))
            continue;

        CameraId rigCamId(calibrationResult.stringToCameraId().at(currCamId));

        if (!calibratedRig.cameras().contains(rigCamId))
            continue;

        CalibratedRig::Camera rigCamera = calibratedRig.cameras().at(rigCamId);

        const Pose& currCamPose = rigCamera.pose();
        MultiCameraCalibrationSummaryPanel* page = summaryNotebook->GetCameraPage(currWxCamId);

        page->SetCalibrationError(rigCamera.rmsError());

        page->SetBaseline(MultiCameraCalibrationOperationUtility::computeBaseline(currCamPose));

        {
            TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> paramsTask = MultiCameraCalibrationOperationUtility::poseAsRotationParameters(currCamPose);

            updateLogs(paramsTask.takeLogs());

            std::vector<std::shared_ptr<ParameterInfo>> params = paramsTask.tryGetPayload().value_or(std::vector<std::shared_ptr<ParameterInfo>>{});

            paramsTask = MultiCameraCalibrationOperationUtility::poseAsRotationParameters(currCamPose, true);

            updateLogs(paramsTask.takeLogs());

            UtilityFunctions::moveInto(paramsTask.tryGetPayload().value_or(std::vector<std::shared_ptr<ParameterInfo>>{}), params);

            page->SetParameters(
                params,
                MultiCameraCalibrationSummaryPanel::ParameterLocation::ROTATION
            );
        }

        {
            TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> paramsTask = MultiCameraCalibrationOperationUtility::poseAsTranslationParameters(currCamPose);

            updateLogs(paramsTask.takeLogs());

            page->SetParameters(
                paramsTask.tryGetPayload().value_or(std::vector<std::shared_ptr<ParameterInfo>>{}),
                MultiCameraCalibrationSummaryPanel::ParameterLocation::TRANSLATION
            );
        }
    }

    {
        const std::vector<EvaluatedCalibratedFrameSetEntry>& evalEntries = calibrationResult.evaluatedSets();

        UpdateEntries(evalEntries);

        const std::optional<std::uint32_t> selectedEntry = view_->GetDatasetPanel()->GetSelectedEntry();

        for (const auto& e : evalEntries)
        {
            if (selectedEntry.has_value())
            {
                if (FrameSetMap::Id(selectedEntry.value()) == e.mapId())
                {
                    UpdatePluginResults(e.frameSet().assessments());

                    break;
                }
            }
            else
            {
                UpdatePluginResults(e.frameSet().assessments());
            }
        }
    }

    {
        UpdatePluginResults(calibrationResult.rig().assessments());
    }

    {
        if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        {
            const auto [pluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();
            if (pluginLocation == EvaluationPanel::PluginLocation::PER_SEQUENCE)
            {
                pluginRenderer_->render(pluginId.ToStdString(), calibrationResult, model_->sharedRig().get());
            }
        }
        else if (view_->GetCamerasPanel()->Is3DRigChecked())
        {
            DoView3DRig(calibrationResult);
        }
    }
}

void MultiCameraCalibrationOperationController::ClearCalibration()
{
    MultiCameraCalibrationSummary* summaryPanel = view_->GetSummaryPanel();
    summaryPanel->SetCalibrationError(-1.0);

    MultiCameraCalibrationSummaryNotebook* summaryNotebook = summaryPanel->GetSummaryNotebook();
    summaryNotebook->SetCameras({});

    EvaluationPanel* evaluationPanel = view_->GetEvaluationPanel();
    evaluationPanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
    evaluationPanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_SEQUENCE);

    MultiCameraCalibrationCamerasPanel* camerasPanel = view_->GetCamerasPanel();
    camerasPanel->GetAuxiliaryPanel()->ClearData();
}

void MultiCameraCalibrationOperationController::ClearAllDisplay()
{
    const std::vector<wxString> camerasIds = view_->GetCamerasPanel()->GetCameras();

    for (const auto& id : camerasIds) view_->GetCamerasPanel()->GetImageDisplay(id)->ClearDisplay();
}

BoardRenderer::DrawOptions MultiCameraCalibrationOperationController::getDrawOptions() const
{
    BoardRenderer::DrawOptions drawOptions;
    drawOptions.drawBoard = view_->GetCamerasPanel()->IsDrawBoardEnabled();
    drawOptions.drawMarks = view_->GetCamerasPanel()->IsDrawMarksEnabled();
    drawOptions.drawWCS = view_->GetCamerasPanel()->IsDrawWCSEnabled();

    return drawOptions;
}

//
void MultiCameraCalibrationOperationController::SelectEntry(const DatasetEntryEvent& event)
{
    EvaluationPanel* evaluationpanel = view_->GetEvaluationPanel();

    if (!view_->GetDatasetPanel()->IsEntrySelected())
    {
        evaluationpanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        ClearAllDisplay();

        return;
    }

    const std::uint32_t entryMapId = event.GetEntryId();
    const FrameSetMap::Id mapId(entryMapId);

    std::optional<std::shared_ptr<DetectionFrameSetResult>> set = model_->getSet(mapId);
    if (!set.has_value())
    {
        updateLogs(Log("Board id " + wxString::Format("%" PRIu32, entryMapId) + " does not exists"));

        return;
    }

    UpdateAllImageDisplay(set->get()->frameSet());

    std::optional<MultiCameraCalibrationResult> calibRes = model_->getLastCalibrationResult();
    if (!calibRes.has_value())
        return;

    const std::vector<EvaluatedCalibratedFrameSetEntry>& evalSets = calibRes->evaluatedSets();
    auto it = std::find_if(
        evalSets.begin(), evalSets.end(),
        [&mapId](const EvaluatedCalibratedFrameSetEntry& e) { return e.mapId() == mapId; }
    );

    if (it != evalSets.end())
        UpdatePluginResults(it->frameSet().assessments());
    else
        evaluationpanel->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
}

void MultiCameraCalibrationOperationController::OnSelectEntry(const DatasetEntryEvent& event)
{
    SelectEntry(event);
}

//
void MultiCameraCalibrationOperationController::SetActiveEntry(const DatasetEntryEvent& event)
{
    const std::uint32_t frameSetMapId = event.GetEntryId();
    const FrameSetMap::Id mapId(frameSetMapId);
    const bool include = static_cast<bool>(event.GetInt());

    view_->SetUiState(MultiCameraCalibrationOperation::UiState::CALIBRATION);

    const bool success = model_->includeSet(mapId, include);

    if (!success)
    {
        view_->SetUiState(MultiCameraCalibrationOperation::UiState::IDLE);

        updateLogs(Log("Board id " + wxString::Format("%" PRIu32, frameSetMapId) + " does not exists"));
    }

    if (!include)
        UpdateEntry({ mapId, model_->getSet(mapId).value() });
}

void MultiCameraCalibrationOperationController::OnSetActiveEntry(const DatasetEntryEvent& event)
{
    SetActiveEntry(event);
}

//
void MultiCameraCalibrationOperationController::DatasetAction(const wxCommandEvent& event)
{
    CalibrationDatasetActions::Action action = static_cast<CalibrationDatasetActions::Action>(event.GetInt());

    switch (action)
    {
        case CalibrationDatasetActions::Action::INCLUDE_ALL:
            model_->includeAllSets();

            break;

        case CalibrationDatasetActions::Action::EXCLUDE_ALL:
            model_->includeAllSets(false);

            break;

        case CalibrationDatasetActions::Action::INCLUDE_PROBLEMATIC:
            model_->includeProblematic();

            break;

        case CalibrationDatasetActions::Action::EXCLUDE_PROBLEMATIC:
            model_->includeProblematic(false);

            break;

        case CalibrationDatasetActions::Action::INVERT:
            model_->invertSetInclusion();

            break;
    }

    std::optional<MultiCameraCalibrationResult> calibrationResult = model_->getLastCalibrationResult();
    if (calibrationResult.has_value())
    {
        const std::vector<EvaluatedCalibratedFrameSetEntry>& evaluatedSets = calibrationResult->evaluatedSets();
        std::unordered_set<FrameSetMap::Id> excluded = model_->excludedSetsIds();

        for (const auto& e : evaluatedSets)
        {
            FrameSetMap::Id mapId = e.mapId();

            if (excluded.contains(mapId))
                UpdateEntry({ mapId, model_->getSet(mapId).value() });
            else
                UpdateEntry(e);
        }
    }
}

void MultiCameraCalibrationOperationController::OnDatasetAction(const wxCommandEvent& event)
{
    DatasetAction(event);
}

//
void MultiCameraCalibrationOperationController::StartCalibration()
{
    view_->SetUiState(MultiCameraCalibrationOperation::UiState::CALIBRATION);

    TaskEnqueueResult res = model_->calibrateRig();

    if (res.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
    {
        view_->SetUiState(MultiCameraCalibrationOperation::UiState::IDLE);
    }

    updateLogs(res.getLogs());
}

void MultiCameraCalibrationOperationController::OnStartCalibration(const wxCommandEvent& event)
{
    StartCalibration();
}

//
void MultiCameraCalibrationOperationController::SaveCalibration()
{
    std::optional<MultiCameraCalibrationResult> calibRes = model_->getLastCalibrationResult();
    if (!calibRes.has_value())
        return;

    wxString message = "Save calibration .json File";
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    TaskResult saveRes = MultiCameraCalibrationOperationUtility::saveCalibration(
        wxFilePath->ToStdString(),
        calibRes.value()
    );

    updateLogs(saveRes.takeLogs());
}

void MultiCameraCalibrationOperationController::OnSaveCalibration(const wxCommandEvent& event)
{
    SaveCalibration();
}

//
void MultiCameraCalibrationOperationController::ShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = view_->GetCamerasPanel();
    const std::string pluginId = event.GetString().ToStdString();
    const bool isChecked = static_cast<bool>(event.GetInt());

    std::optional<std::uint32_t> opt_mapId = view_->GetDatasetPanel()->GetSelectedEntry();

    // Convert and display board sequence deb result
    if (isChecked)
    {
        std::optional<MultiCameraCalibrationResult> calibRes = model_->getLastCalibrationResult();
        if (!calibRes.has_value())
            return;

        camPanel->UseAuxiliaryPanel();

        // Convert debug result
        pluginRenderer_->render(pluginId, calibRes.value(), model_->sharedRig().get());
    }
    else
    {
        camPanel->UseImageDisplay();

        // No board to display if no rendered board
        if (!opt_mapId.has_value())
        {
            ClearAllDisplay();
        }
        else // ...fallback to displaying rendered board image
        {
            std::optional<std::shared_ptr<DetectionFrameSetResult>> set = model_->getSet(FrameSetMap::Id(opt_mapId.value()));

            if (set.has_value())
            {
                UpdateAllImageDisplay(set->get()->frameSet());
            }
        }
    }
}

void MultiCameraCalibrationOperationController::OnShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    ShowPerSequenceDebugResult(event);
}

//
void MultiCameraCalibrationOperationController::DrawOptionsChanged()
{
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        return;

    if (view_->GetCamerasPanel()->Is3DRigChecked())
        return;

    std::optional<std::uint32_t> opt_boardResId = view_->GetDatasetPanel()->GetSelectedEntry();

    if (!opt_boardResId.has_value())
        return;

   FrameSetMap::Id mapId(opt_boardResId.value());

    std::optional<std::shared_ptr<DetectionFrameSetResult>> set = model_->getSet(mapId).value_or(nullptr);

    if (set)
    {
        UpdateAllImageDisplay(set->get()->frameSet());
    }
}

void MultiCameraCalibrationOperationController::OnDrawOptionChanged(wxCommandEvent& event)
{
    DrawOptionsChanged();
}

//
void MultiCameraCalibrationOperationController::DoView3DRig(std::optional<MultiCameraCalibrationResult> calibrationResult)
{
    MultiCameraCalibrationCamerasPanel* camerasPanel = view_->GetCamerasPanel();

    auto* panel = dynamic_cast<RigScenePanel*>(camerasPanel->GetAuxiliaryPanel());

    if (!panel)
    {
        panel = new RigScenePanel(camerasPanel);

        camerasPanel->SetAuxiliaryPanel(panel);
    }

    std::optional<MultiCameraCalibrationResult> calibRes = model_->getLastCalibrationResult();

    if (calibRes.has_value())
    {
        panel->SetData(std::move(calibRes.value()));
    }
}

void MultiCameraCalibrationOperationController::View3DRig(const wxCommandEvent& event)
{
    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
        return;

    const bool isChecked = static_cast<bool>(event.GetInt());
    MultiCameraCalibrationCamerasPanel* camerasPanel = view_->GetCamerasPanel();

    if (isChecked)
    {
        DoView3DRig(model_->getLastCalibrationResult());

        camerasPanel->UseAuxiliaryPanel();
    }
    else
    {
        ClearAllDisplay();

        camerasPanel->UseImageDisplay();
    }
}

void MultiCameraCalibrationOperationController::OnView3DRig(wxCommandEvent& event)
{
    View3DRig(event);
}

//
void MultiCameraCalibrationOperationController::rigCalibration(const MessageTaskP<MultiCameraCalibrationResult>& msg)
{
    const MessageTaskBodyP<MultiCameraCalibrationResult>& body = msg.body();

    switch (body.status())
    {
        case MessageTaskBody::TaskStatus::PENDING:
            if (view_->GetUiState() == MultiCameraCalibrationOperation::UiState::IDLE)
                view_->SetUiState(MultiCameraCalibrationOperation::UiState::CALIBRATION);

            break;

        case MessageTaskBody::TaskStatus::REJECTED:
        case MessageTaskBody::TaskStatus::STARTED:
            break;

        case MessageTaskBody::TaskStatus::SUCCESS:
            UpdateCalibration(body.getPayload());
            view_->SetUiState(MultiCameraCalibrationOperation::UiState::IDLE);

            break;

        case MessageTaskBody::TaskStatus::FAIL:
            ClearCalibration();
            view_->SetUiState(MultiCameraCalibrationOperation::UiState::IDLE);

            break;
    }

    updateLogsMessage(msg);
}

void MultiCameraCalibrationOperationController::onRigCalibration(const MessageTaskP<MultiCameraCalibrationResult>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        rigCalibration(msg);
        });
}

//
void MultiCameraCalibrationOperationController::frameSetReevaluated(const MessageP<std::vector<EvaluatedCalibratedFrameSetEntry>>& msg)
{
    const std::vector<EvaluatedCalibratedFrameSetEntry>& evalEntries = msg.body().getPayload();

    const std::optional<std::uint32_t> selectedEntry = view_->GetDatasetPanel()->GetSelectedEntry();

    for (const auto& e : evalEntries)
    {
        UpdateEntry(e);

        if (selectedEntry.has_value())
        {
            if (FrameSetMap::Id(selectedEntry.value()) == e.mapId())
                UpdatePluginResults(e.frameSet().assessments());
        }
        else
        {
            UpdatePluginResults(e.frameSet().assessments());
        }
    }
}

void MultiCameraCalibrationOperationController::onFrameSetReevaluated(const MessageP<std::vector<EvaluatedCalibratedFrameSetEntry>>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        frameSetReevaluated(msg);
        });
}

//
void MultiCameraCalibrationOperationController::rigReevaluated(const MessageP<EvaluatedCalibratedRig>& msg)
{
    UpdatePluginResults(msg.body().getPayload().assessments());

    if (view_->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [pluginId, pluginLocation] = view_->GetEvaluationPanel()->GetSelectedDebPlugin().value();
        if (pluginLocation == EvaluationPanel::PluginLocation::PER_SEQUENCE)
        {
            std::optional<MultiCameraCalibrationResult> calibrationResult = model_->getLastCalibrationResult();
            if (calibrationResult.has_value())
                pluginRenderer_->render(pluginId.ToStdString(), calibrationResult.value(), model_->sharedRig().get());
        }
    }
}

void MultiCameraCalibrationOperationController::onRigReevaluated(const MessageP<EvaluatedCalibratedRig>& msg)
{
    wxTheApp->CallAfter([this, msg]() {
        rigReevaluated(msg);
        });
}
