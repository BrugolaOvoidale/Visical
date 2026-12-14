#include "MonocularDetectionViewMode.hpp"
#include <cinttypes>
#include <ImageConverter.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/BoardsFOVCoverageCheck/BoardsFOVCoverageCheck.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryDTO.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/FOVCoverageCheckPanel.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/operation/DetectionOperationUtility.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include "MultiCameraDetectionViewState.hpp"
#include "MultiCameraDetectionResultView.hpp"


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

/////////////////////////////////////////////////////

MonocularDetectionViewMode::MonocularDetectionViewMode(
    Context ctx,
    const std::shared_ptr<Logger>& logger)
    : DetectionViewModeBase(std::move(ctx), logger)
{
}

/////////////////////////////////////////////////////

bool MonocularDetectionViewMode::ListensToPerCameraSequences() const
{
    return true;
}

void MonocularDetectionViewMode::RefreshUI()
{
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();
    std::optional<DetectionModelProxy> detector = context.model->getDetector(currentCameraId);

    // (the controller already checked that the detector exists)
    std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>> map = detector->detections().getAll();

    std::shared_ptr<EvaluatedBoardSequence> evalSequence = detector->getEvaluatedSequence();

    for (const auto& [id, detRes] : map)
    {
        UpdateBoard(id, detRes);
    }

    if (evalSequence)
        UpdatePluginResults(evalSequence->assessments());

    context.view->GetCamerasPanel()->UseImageDisplay(currentCameraId);
}

void MonocularDetectionViewMode::OnUiTick(const MultiCameraDetectionOperationUtility::Mail& mail)
{
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();
    const std::shared_ptr<MultiCameraDetectionResultView>& entryResView = mail.detectionResultView();
    const std::optional<MultiCameraDetectionOperationUtility::Mail::BoardSequence>& evalSequence = mail.evaluatedBoardSequence();

    // Single Entry
    if (entryResView)
    {
        const std::shared_ptr<DetectionFrameSetResult>& detRes = entryResView->frameSetResult().second->object();
        const std::shared_ptr<DetectionResult>& boardDetRes = entryResView->frameSetResult().second->object()->frameSet().at(currentCameraId);

        switch (detRes->source())
        {
        case DetectionResult::Source::CAMERA_SNAPSHOT:
        case DetectionResult::Source::FILE:
        {
            const DetectionModelProxy detector = context.model->getDetector(currentCameraId).value();
            const DetectionMap::Id mapId = detector.detections().findId(boardDetRes->id()).value();

            UpdateBoard(
                mapId,
                boardDetRes
            );

            break;
        }

        case DetectionResult::Source::CAMERA_LIVE:
            context.viewState->SetCurrentLiveId(detRes->frameSetMetadata()->id().get());

            break;
        }

        if (!context.view->GetDatasetPanel()->IsEntrySelected())
            context.viewState->SetCurrentRenderedId(detRes->frameSetMetadata()->id().get());

        if (!context.view->GetDatasetPanel()->IsEntrySelected() ||
            context.view->GetDatasetPanel()->GetSelectedEntry() == entryResView->frameSetResult().first.get())
        {
            context.view->GetCamerasPanel()->GetImageDisplay(currentCameraId)->SetImage(entryResView->wxFrameSetImages().at(currentCameraId));

            UpdatePluginResults(boardDetRes->evaluatedBoard()->assessments());
        }
    }


    // Entry sequence
    {
        if (evalSequence.has_value() && evalSequence->cameraId == currentCameraId)
        {
            UpdatePluginResults(evalSequence->sequence->assessments());
        }
    }

    // If the "Show plugin debug" is checked, we want to render it
    if (context.view->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [wxPluginId, pluginLocation] = context.view->GetEvaluationPanel()->GetSelectedDebPlugin().value();
        const std::string pluginId = wxPluginId.ToStdString();

        // Per-entry
        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {
            if (entryResView)
            {
                if (!context.view->GetDatasetPanel()->IsEntrySelected() ||
                    context.view->GetDatasetPanel()->GetSelectedEntry() == entryResView->frameSetResult().first.get())
                {
                    const std::shared_ptr<EvaluatedBoard>& evalBoard = entryResView->frameSetResult().second
                        ->object()
                        ->frameSet().at(currentCameraId)
                        ->evaluatedBoard();

                    pluginRenderer_->render(pluginId, evalBoard);
                }
            }
        }
        else
        {
            if (evalSequence->cameraId == currentCameraId)
            {
                if (pluginId == BoardsFOVCoverageCheck::ID)
                    updateFovCoveragePlugin(evalSequence.has_value() ? evalSequence->sequence : nullptr);
                else if (evalSequence.has_value())
                    pluginRenderer_->render(pluginId, evalSequence->sequence);
            }
        }
    }
}

void MonocularDetectionViewMode::UpdateEntry(const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet)
{
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();
    const std::shared_ptr<DetectionResult>& boardRes = evaluatedSet->object()->frameSet().at(currentCameraId);

    std::optional<DetectionModelProxy> detector = context.model->getDetector(currentCameraId);
    if (!detector.has_value())
        return;

    std::optional<DetectionMap::Id> mapId = detector->detections().findId(boardRes->id());
    if (!mapId.has_value())
        return;

    UpdateBoard(mapId.value(), boardRes);
}

void MonocularDetectionViewMode::SelectEntry(std::uint32_t mapId)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const std::string currentCameraId = camPanel->GetSelectedCamera().ToStdString();

    if (!context.view->GetDatasetPanel()->IsEntrySelected())
    {
        camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();

        context.view->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        context.viewState->UnsetCurrentRenderedId();

        return;
    }

    std::optional<DetectionModelProxy> detector = context.model->getDetector(currentCameraId);
    if (!detector.has_value())
        return;

    DetectionMap::Info detections = detector->detections();

    std::optional<std::shared_ptr<DetectionResult>> opt_boardRes = detections.at(DetectionMap::Id(mapId));
    if (!opt_boardRes.has_value())
    {
        updateLogs(
            Log("Board slot id " + wxString::Format("% does not exists" PRIu32, mapId))
        );

        return;
    }

    const std::shared_ptr<DetectionResult>& boardRes = opt_boardRes.value();
    std::optional<FrameSetMetadata::Id> frameSetId = context.model->findFrameSetId(currentCameraId, boardRes->id());

    if (!frameSetId.has_value())
        return;

    const std::shared_ptr<EvaluatedBoard>& evalBoard = boardRes->evaluatedBoard();

    if (context.view->GetEvaluationPanel()->IsShowDebPluginSelected())
    {
        const auto [wxPluginId, pluginLocation] = context.view->GetEvaluationPanel()->GetSelectedDebPlugin().value();

        if (pluginLocation == EvaluationPanel::PluginLocation::PER_ENTRY)
        {
            pluginRenderer_->render(wxPluginId.ToStdString(), evalBoard);
        }
    }

    camPanel->GetImageDisplay(currentCameraId)->SetImage(
        ImageConverter::toWx(BoardRenderer::render(*evalBoard->object(), getDrawOptions()))
    );

    UpdatePluginResults(evalBoard->assessments());

    context.viewState->SetCurrentRenderedId(frameSetId->get());
}

void MonocularDetectionViewMode::RemoveEntry(std::uint32_t mapId)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const std::string currentCameraId = camPanel->GetSelectedCamera().ToStdString();

    context.view->GetDatasetPanel()->RemoveEntry(mapId);

    std::optional<DetectionModelProxy> detector = context.model->getDetector(currentCameraId);
    if (!detector.has_value())
        return;

    std::optional<DetectionMap::Id> nextId = detector->removeDetection(DetectionMap::Id(mapId));

    if (!nextId.has_value())
    {
        ClearAllDisplay();
        context.view->GetDatasetPanel()->UnselectEntry();
        context.view->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        context.viewState->UnsetCurrentRenderedId();

        updateLogs(Log("Board slot id " + wxString::Format("% does not exists" PRIu32, mapId)));
        return;
    }

    std::optional<FrameSetMetadata::Id> frameSetId = context.model->findFrameSetId(currentCameraId, nextId.value());
    if (!frameSetId.has_value())
        return;

    if (nextId > DetectionMap::Id(0))
    {
        const std::shared_ptr<EvaluatedBoard>& evalBoard = detector->detections().at(nextId.value())->evaluatedBoard();

        // If the "Show plugin debug" is checked and the plugin is a Per-board plugin, we want to render it
        // Removing a board will trigger a sequence revaluation in the Model,
        // so plugin debugs per-sequence will be updated, and 'OnUiTick()' will take care of the rendering,
        // hence here we only need to check if pluginLocation is Per-board
        if (context.view->GetEvaluationPanel()->IsShowDebPluginSelected())
        {
            const auto [wxPluginId, pluginLocation] = context.view->GetEvaluationPanel()->GetSelectedDebPlugin().value();

            pluginRenderer_->render(wxPluginId.ToStdString(), evalBoard);
        }

        camPanel->GetImageDisplay(currentCameraId)->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*evalBoard->object(), getDrawOptions()))
        );

        UpdatePluginResults(evalBoard->assessments());

        context.view->GetDatasetPanel()->SelectEntry(nextId->get());

        context.viewState->SetCurrentRenderedId(frameSetId->get());
    }
    else
    {
        camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();
        context.view->GetDatasetPanel()->UnselectEntry();
        context.view->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        context.viewState->UnsetCurrentRenderedId();
    }
}

void MonocularDetectionViewMode::RemoveAllEntries()
{
    ClearSessionView();

    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();
    context.model->getDetector(currentCameraId)->removeAllDetections();
}

void MonocularDetectionViewMode::ClearSessionView()
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const std::string currentCameraId = camPanel->GetSelectedCamera().ToStdString();

    camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();

    camPanel->GetAuxiliaryPanel()->ClearData();
}

void MonocularDetectionViewMode::ShowPerEntryDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const bool isChecked = static_cast<bool>(event.GetInt());
    const std::string pluginId = event.GetString().ToStdString();
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();

    std::optional<std::uint64_t> opt_frameSetId = context.viewState->GetCurrentRenderedId();

    std::shared_ptr<EvaluatedBoard> evalBoard;
    if (opt_frameSetId.has_value())
    {
        const FrameSetMetadata::Id frameSetId(opt_frameSetId.value());

        EvaluatedFrameSetMap::Info detections = context.model->detections();

        std::shared_ptr<EvaluatedFrameSet> evalSet =
            detections.contains(frameSetId) ?
            detections.at(frameSetId) :
            context.model->getLiveDetectionResult(frameSetId).value_or(nullptr);

        evalBoard = evalSet ?
            evalSet->object()->frameSet().at(currentCameraId)->evaluatedBoard() :
            nullptr;
    }

    // Convert and display board deb result
    if (isChecked)
    {
        // Convert debug result
        pluginRenderer_->render(pluginId, evalBoard);

        camPanel->UseAuxiliaryPanel();
    }
    else
    {
        if (evalBoard)
        {
            camPanel->GetImageDisplay(currentCameraId)->SetImage(
                ImageConverter::toWx(BoardRenderer::render(*evalBoard->object(), getDrawOptions()))
            );
        }
        else
        {
            camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();
        }

        camPanel->UseImageDisplay();
    }
}

void MonocularDetectionViewMode::ShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const bool isChecked = static_cast<bool>(event.GetInt());
    const std::string pluginId = event.GetString().ToStdString();
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();

    // Convert and display board sequence deb result
    if (isChecked)
    {
        std::optional<DetectionModelProxy> detector = context.model->getDetector(currentCameraId);

        // Convert debug result
        if (pluginId == BoardsFOVCoverageCheck::ID)
            updateFovCoveragePlugin(detector->getEvaluatedSequence());
        else
            pluginRenderer_->render(pluginId, detector->getEvaluatedSequence());

        camPanel->UseAuxiliaryPanel();
    }
    else
    {
        std::optional<std::uint64_t> opt_frameSetId = context.viewState->GetCurrentRenderedId();

        // rendered board image
        if (!opt_frameSetId.has_value())
        {
            const FrameSetMetadata::Id frameSetId(opt_frameSetId.value());
            EvaluatedFrameSetMap::Info detections = context.model->detections();
            std::optional<std::shared_ptr<EvaluatedFrameSet>> evalSet =
                detections.contains(frameSetId) ?
                detections.at(frameSetId) :
                context.model->getLiveDetectionResult(frameSetId).value_or(nullptr);

            if (evalSet)
            {
                const std::shared_ptr<EvaluatedBoard>& evalBoard = evalSet->get()->object()->frameSet().at(currentCameraId)->evaluatedBoard();

                camPanel->GetImageDisplay(currentCameraId)->SetImage(
                    ImageConverter::toWx(BoardRenderer::render(*evalBoard->object(), getDrawOptions()))
                );
            }
            else
            {
                camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();
            }
        }
        else
        {
            camPanel->GetImageDisplay(currentCameraId)->ClearDisplay();
        }

        camPanel->UseImageDisplay();
    }
}

void MonocularDetectionViewMode::RedrawBoards(const std::shared_ptr<EvaluatedFrameSet>& evalFrameSet)
{
    const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSetRes = evalFrameSet->object()->frameSet();
    const wxString cameraId = context.view->GetCamerasPanel()->GetSelectedCamera();
    const std::shared_ptr<Board>& board = frameSetRes.at(cameraId.ToStdString())->evaluatedBoard()->object();

    context.view->GetCamerasPanel()->GetImageDisplay(cameraId)->SetImage(
        ImageConverter::toWx(BoardRenderer::render(*board, getDrawOptions()))
    );
}

/////////////////////////////////////////////////////

void MonocularDetectionViewMode::UpdateBoard(
    DetectionMap::Id id,
    const std::shared_ptr<DetectionResult>& boardRes)
{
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

    const wxString timestampValue = FormatTimePoint(boardRes->evaluatedBoard()->object()->image().systemTimepoint());

    std::unordered_map<wxString, wxString> metadata;
    metadata.emplace(METADATA_IMAGE_TIMESTAMP, timestampValue);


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


    DatasetEntryDTO entryDTO(
        id.get(),
        src,
        err,
        evalStatus,
        metadata
    );

    const bool updateSuccess = context.view->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        context.view->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

std::optional<CvImage> MonocularDetectionViewMode::getCurrentImage() const
{
    const std::string currentCameraId = context.view->GetCamerasPanel()->GetSelectedCamera().ToStdString();

    std::optional<CvImage> currImg;
    const std::optional<std::uint64_t> currId = context.viewState->GetCurrentRenderedId();
    if (currId.has_value())
    {
        FrameSetMetadata::Id detId(currId.value());

        std::shared_ptr<EvaluatedFrameSet> evalSet = context.model->detections().find(detId).value_or(
            context.model->getLiveDetectionResult(detId).value_or(nullptr)
        );
        if (evalSet)
        {
            currImg = evalSet->object()->frameSet().at(currentCameraId)->evaluatedBoard()->object()->image();
        }
    }

    return currImg;
}

void MonocularDetectionViewMode::updateFovCoveragePlugin(const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence) const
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

    CamerasPanel* camPanel = context.view->GetCamerasPanel();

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