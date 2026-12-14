#include "MultiCameraDetectionViewMode.hpp"
#include <cinttypes>
#include <ImageConverter.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/PoseDiversityCheck/PoseDiversityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/ConnectivityCheck/ConnectivityCheck.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/plugins/RigFOVCoverageCheck/RigFOVCoverageCheck.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/evaluation/EvaluationPanel.hpp>
#include <mvc/view/detection_calibration/common/dataset/DatasetEntryDTO.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanelEvents.hpp>
#include <mvc/view/detection_calibration/common/rendering_panel/RigFOVCoverageCheckPanel.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/operation/DetectionOperationUtility.hpp>
#include <gui_elements/image_panel/ImagePanel.hpp>
#include "MultiCameraDetectionViewState.hpp"
#include "MultiCameraDetectionResultView.hpp"


static const wxString SNAP_TAG{ "SNAP" };
static const wxString LIVE_TAG{ "LIVE" };
static const wxString METADATA_PROBLEMATIC_CAMERAS{ "These cameras have produced frames with quality issues: " };

/////////////////////////////////////////////////////

MultiCameraDetectionViewMode::MultiCameraDetectionViewMode(
    Context ctx,
    const std::shared_ptr<Logger>& logger)
    : DetectionViewModeBase(std::move(ctx), logger)
{
}

/////////////////////////////////////////////////////

bool MultiCameraDetectionViewMode::ListensToPerCameraSequences() const
{
    return false;
}

void MultiCameraDetectionViewMode::RefreshUI()
{
    std::map<EvaluatedFrameSetMap::Id, std::shared_ptr<EvaluatedFrameSet>> map = context.model->detections().getAll();

    std::shared_ptr<EvaluatedFrameSetSequence> evalSequence = context.model->getEvaluatedSequence();

    std::vector<std::shared_ptr<PluginResult>> seqAssessments;
    if (evalSequence)
        seqAssessments = evalSequence->assessments();

    for (const auto& [id, evalSet] : map)
    {
        UpdateBoard(id, evalSet);
    }

    UpdatePluginResults(seqAssessments);
}

void MultiCameraDetectionViewMode::OnUiTick(const MultiCameraDetectionOperationUtility::Mail& mail)
{
    const std::shared_ptr<MultiCameraDetectionResultView>& entryResView = mail.detectionResultView();
    const std::shared_ptr<EvaluatedFrameSetSequence>& evalSequence = mail.evaluatedFrameSetSequence();

    // Single Entry
    if (entryResView)
    {
        const std::shared_ptr<DetectionFrameSetResult>& detRes = entryResView->frameSetResult().second->object();
        const EvaluatedFrameSetMap::Id frameSetMapId = entryResView->frameSetResult().first;

        switch (detRes->source())
        {
        case DetectionResult::Source::CAMERA_SNAPSHOT:
        case DetectionResult::Source::FILE:
        {
            UpdateBoard(
                frameSetMapId,
                entryResView->frameSetResult().second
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
            EvaluatedFrameSetMap::Id(context.view->GetDatasetPanel()->GetSelectedEntry().value()) == frameSetMapId)
        {
            UpdateAllImageDisplay(mail.detectionResultView()->wxFrameSetImages());

            UpdatePluginResults(entryResView->frameSetResult().second->assessments());
        }
    }


    // Entry sequence
    {
        if (evalSequence)
        {
            UpdatePluginResults(evalSequence->assessments());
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
                    context.view->GetDatasetPanel()->GetSelectedEntry().value() == entryResView->frameSetResult().first.get())
                {
                    pluginRenderer_->render(
                        pluginId,
                        entryResView ? entryResView->frameSetResult().second : nullptr,
                        context.rig.get()
                    );
                }
            }
        }
        else
        {
            if (pluginId == RigFOVCoverageCheck::ID)
                updateFovCoveragePlugin(evalSequence);
            else if (evalSequence)
                pluginRenderer_->render(pluginId, evalSequence, context.rig.get());
        }
    }
}

void MultiCameraDetectionViewMode::UpdateEntry(const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet)
{
    std::optional<EvaluatedFrameSetMap::Id> mapId = context.model->detections().findId(evaluatedSet->object()->frameSetMetadata()->id());
    if (!mapId.has_value())
        return;

    UpdateBoard(mapId.value(), evaluatedSet);
}

void MultiCameraDetectionViewMode::SelectEntry(std::uint32_t mapId)
{
    std::optional<std::pair<wxString, EvaluationPanel::PluginLocation>> pluginDebSel = context.view->GetEvaluationPanel()->GetSelectedDebPlugin();
    const bool perEntryDebSelected = pluginDebSel.has_value() && pluginDebSel->second == EvaluationPanel::PluginLocation::PER_ENTRY;

    if (!context.view->GetDatasetPanel()->IsEntrySelected())
    {
        ClearAllDisplay();

        if (perEntryDebSelected)
        {
            context.view->GetCamerasPanel()->GetAuxiliaryPanel()->ClearData();
        }

        context.view->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);

        context.viewState->UnsetCurrentRenderedId();

        return;
    }

    std::shared_ptr<EvaluatedFrameSet> evalSet;
    try
    {
        evalSet = context.model->detections().at(EvaluatedFrameSetMap::Id(mapId));
    }
    catch (...)
    {
        updateLogs(
            Log("Frame set slot id " + std::to_string(mapId) + " does not exists")
        );

        return;
    }

    if (perEntryDebSelected)
    {
        pluginRenderer_->render(pluginDebSel->first.ToStdString(), evalSet, context.rig.get());
    }

    UpdateAllImageDisplay(evalSet->object()->frameSet());

    UpdatePluginResults(evalSet->assessments());

    context.viewState->SetCurrentRenderedId(evalSet->object()->frameSetMetadata()->id().get());
}

void MultiCameraDetectionViewMode::RemoveEntry(std::uint32_t mapId)
{
    context.view->GetDatasetPanel()->RemoveEntry(mapId);

    std::optional<EvaluatedFrameSetMap::Id> newIdx = context.model->removeDetectionResults(EvaluatedFrameSetMap::Id(mapId));
    if (!newIdx.has_value())
        return;

    EvaluatedFrameSetMap::Id newIdx_value = newIdx.value();
    if (newIdx_value > EvaluatedFrameSetMap::Id(0))
    {
        std::shared_ptr<EvaluatedFrameSet> evalSet = context.model->detections().at(newIdx_value);

        // If the "Show plugin debug" is checked and the plugin is a Per-board plugin, we want to render it.
        // Removing a board will trigger a sequence revaluation in the Model,
        // so plugin debugs per-sequence will be updated, and 'OnUiTick()' will take care of the rendering
        if (context.view->GetEvaluationPanel()->IsShowDebPluginSelected())
        {
            const auto [wxPluginId, _] = context.view->GetEvaluationPanel()->GetSelectedDebPlugin().value();

            pluginRenderer_->render(wxPluginId.ToStdString(), evalSet, context.rig.get());
        }

        UpdateAllImageDisplay(evalSet->object()->frameSet());

        UpdatePluginResults(evalSet->assessments());

        const std::uint64_t frameSetId = evalSet->object()->frameSetMetadata()->id().get();

        context.view->GetDatasetPanel()->SelectEntry(newIdx_value.get());

        context.viewState->SetCurrentRenderedId(frameSetId);
    }
    else
    {
        ClearAllDisplay();
        context.view->GetDatasetPanel()->UnselectEntry();
        context.view->GetEvaluationPanel()->ClearAllPlugins(EvaluationPanel::PluginLocation::PER_ENTRY);
        context.viewState->UnsetCurrentRenderedId();
    }
}

void MultiCameraDetectionViewMode::RemoveAllEntries()
{
    ClearSessionView();

    context.model->removeAllDetectionsResults();
}

void MultiCameraDetectionViewMode::ClearSessionView()
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();

    camPanel->ClearAllImageDisplay();

    camPanel->GetAuxiliaryPanel()->ClearData();
}

void MultiCameraDetectionViewMode::ShowPerEntryDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const bool isChecked = static_cast<bool>(event.GetInt());
    const std::string pluginId = event.GetString().ToStdString();

    std::optional<std::uint64_t> opt_frameSetId = context.viewState->GetCurrentRenderedId();

    std::shared_ptr<EvaluatedFrameSet> evalSet;
    if (opt_frameSetId.has_value())
    {
        const FrameSetMetadata::Id frameSetId(opt_frameSetId.value());

        evalSet = context.model->detections().find(frameSetId).value_or(
            context.model->getLiveDetectionResult(frameSetId).value_or(nullptr)
        );
    }

    if (isChecked)
    {
        // Convert debug result
        pluginRenderer_->render(pluginId, evalSet, context.rig.get());

        camPanel->UseAuxiliaryPanel();
    }
    else
    {
        if (evalSet)
        {
            UpdateAllImageDisplay(evalSet->object()->frameSet());
        }

        camPanel->UseImageDisplay();
    }
}

void MultiCameraDetectionViewMode::ShowPerSequenceDebugResult(const wxCommandEvent& event)
{
    CamerasPanel* camPanel = context.view->GetCamerasPanel();
    const std::string pluginId = event.GetString().ToStdString();
    const bool isChecked = static_cast<bool>(event.GetInt());
    std::optional<std::uint64_t> optId = context.viewState->GetCurrentRenderedId();

    // Convert and display board sequence deb result
    if (isChecked)
    {
        // Convert debug result
        if (pluginId == RigFOVCoverageCheck::ID)
            updateFovCoveragePlugin(context.model->getEvaluatedSequence());
        else
            pluginRenderer_->render(pluginId, context.model->getEvaluatedSequence(), context.rig.get());

        camPanel->UseAuxiliaryPanel();
    }
    else
    {
        // Displaying rendered board image
        if (optId.has_value())
        {
            FrameSetMetadata::Id frameSetId(optId.value());

            std::shared_ptr<EvaluatedFrameSet> evalSet = context.model->detections().find(frameSetId).value_or(
                context.model->getLiveDetectionResult(frameSetId).value_or(nullptr)
            );

            if (evalSet)
            {
                UpdateAllImageDisplay(evalSet->object()->frameSet());
            }
            else
            {
                ClearAllDisplay();
            }
        }
        else
        {
            ClearAllDisplay();
        }

        camPanel->UseImageDisplay();
    }
}

void MultiCameraDetectionViewMode::RedrawBoards(const std::shared_ptr<EvaluatedFrameSet>& evalFrameSet)
{
    UpdateAllImageDisplay(evalFrameSet->object()->frameSet());
}

/////////////////////////////////////////////////////

void MultiCameraDetectionViewMode::UpdateBoard(
    EvaluatedFrameSetMap::Id id,
    const std::shared_ptr<EvaluatedFrameSet>& evalSet)
{
    wxString src;
    switch (evalSet->object()->source())
    {
    case DetectionResult::Source::FILE:
        src = "IMAGES";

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

    DatasetEntryDTO::Status err = evalSet->object()->isDetected() ?
        DatasetEntryDTO::Status::DETECTED :
        DatasetEntryDTO::Status::NOT_DETECTED;

    DatasetEntryDTO::EvaluationStatus evalStatus = DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED;

    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> frameMap = evalSet->object()->frameSet();
    std::vector<std::string> problematicCameras;

    for (const auto& [camId, detRes] : frameMap)
    {
        if (detRes->evaluatedBoard()->status() == EvaluatedBoard::Status::HAS_ISSUES)
        {
            evalStatus = DatasetEntryDTO::EvaluationStatus::HAS_ISSUES;

            problematicCameras.push_back(camId);
        }
    }

    if (evalStatus != DatasetEntryDTO::EvaluationStatus::HAS_ISSUES)
    {
        switch (evalSet->status())
        {
        case EvaluatedFrameSet::Status::NOT_EVALUATED:
            evalStatus = DatasetEntryDTO::EvaluationStatus::NOT_EVALUATED;

            break;

        case EvaluatedFrameSet::Status::GOOD:
            evalStatus = DatasetEntryDTO::EvaluationStatus::GOOD;

            break;

        case EvaluatedFrameSet::Status::HAS_ISSUES:
            evalStatus = DatasetEntryDTO::EvaluationStatus::HAS_ISSUES;

            break;
        }
    }

    std::unordered_map<wxString, wxString> metadata;

    if (!problematicCameras.empty())
    {
        wxString str;
        for (size_t i = 0; i < problematicCameras.size(); ++i)
        {
            wxString camId{ std::move(problematicCameras[i]) };

            if (i != problematicCameras.size() - 1)
                str += camId + ", ";
            else
                str += camId;
        }

        metadata.emplace(METADATA_PROBLEMATIC_CAMERAS, str);
    }

    DatasetEntryDTO entryDTO(
        id.get(),
        src,
        err,
        evalStatus,
        std::move(metadata)
    );

    const bool updateSuccess = context.view->GetDatasetPanel()->UpdateEntry(entryDTO);

    if (!updateSuccess)
    {
        context.view->GetDatasetPanel()->AppendEntry(entryDTO);
    }
}

void MultiCameraDetectionViewMode::UpdateAllImageDisplay(const std::unordered_map<wxString, wxImage>& images)
{
    for (const auto& [camId, img] : images)
    {
        context.view->GetCamerasPanel()->GetImageDisplay(camId)->SetImage(img);
    }
}

void MultiCameraDetectionViewMode::UpdateAllImageDisplay(const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detSet)
{
    for (const auto& [camId, detRes] : detSet)
    {
        context.view->GetCamerasPanel()->GetImageDisplay(camId)->SetImage(
            ImageConverter::toWx(BoardRenderer::render(*detRes->evaluatedBoard()->object(), getDrawOptions()))
        );
    }
}

std::optional<std::unordered_map<std::string, CvImage>> MultiCameraDetectionViewMode::getCurrentSet() const
{
    std::optional<std::unordered_map<std::string, CvImage>> currSet;
    const std::optional<std::uint64_t> currId = context.viewState->GetCurrentRenderedId();
    if (currId.has_value())
    {
        FrameSetMetadata::Id detId(currId.value());

        std::shared_ptr<EvaluatedFrameSet> evalSet = context.model->detections().find(detId).value_or(
            context.model->getLiveDetectionResult(detId).value_or(nullptr)
        );
        if (evalSet)
        {
            std::unordered_map<std::string, CvImage> tmp;
            for (const auto& [camId, detRes] : evalSet->object()->frameSet())
            {
                tmp.emplace(camId, detRes->evaluatedBoard()->object()->image());
            }

            currSet = std::move(tmp);
        }
    }

    return currSet;
}

void MultiCameraDetectionViewMode::updateFovCoveragePlugin(const std::shared_ptr<EvaluatedFrameSetSequence>& evaluatedSequence) const
{
    const std::vector<std::shared_ptr<PluginResult>>& pluginsResults = evaluatedSequence ?
        evaluatedSequence->assessments() :
        std::vector<std::shared_ptr<PluginResult>>{};

    auto it = std::find_if(
        pluginsResults.begin(), pluginsResults.end(),
        [](const std::shared_ptr<PluginResult>& r) { return r->plugin()->id() == RigFOVCoverageCheck::ID; }
    );

    std::shared_ptr<PluginDebugResult> deb;
    if (it != pluginsResults.end())
        deb = (*it)->debugResult();

    CamerasPanel* camPanel = context.view->GetCamerasPanel();

    auto* panel = dynamic_cast<RigFOVCoverageCheckPanel*>(camPanel->GetAuxiliaryPanel());

    if (!panel)
    {
        panel = new RigFOVCoverageCheckPanel(camPanel);

        camPanel->SetAuxiliaryPanel(panel);
    }

    std::optional<std::unordered_map<std::string, CvImage>> currSet = getCurrentSet();

   std::unordered_map<std::string, CvImage> fullImagesUse;
    if (currSet.has_value())
    {
        fullImagesUse = std::move(currSet.value());
    }
    else if (evaluatedSequence)
    {
        const std::vector<std::shared_ptr<DetectionFrameSetResult>>& detRes = evaluatedSequence->object();
        if (!detRes.empty())
        {
            for (const auto& [camId, detRes] : detRes.back()->frameSet())
            {
                fullImagesUse.emplace(camId, detRes->evaluatedBoard()->object()->image());
            }
        }
    }

    if (!fullImagesUse.empty() && !deb)
    {
        panel->SetFullImages(std::move(fullImagesUse));
    }
    else
    {
        panel->SetData(
            std::move(fullImagesUse),
            std::dynamic_pointer_cast<RigFOVCoverageCheckDebug>(deb)
        );
    }
}
