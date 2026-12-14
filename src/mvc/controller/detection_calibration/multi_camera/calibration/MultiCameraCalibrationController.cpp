#include "MultiCameraCalibrationController.hpp"
#include <wx/app.h>
#include <mvc/view/detection_calibration/common/CalibrationStageViewEvents.hpp>
#include <mvc/view/detection_calibration/monocular/calibration/setup/CalibrationSetup.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/MultiCameraCalibrationPage.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationOperation.hpp>
#include <mvc/view/detection_calibration/multi_camera/calibration/operation/MultiCameraCalibrationCamerasPanel.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <frame_set/FrameSet.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationModel.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/MultiCameraCalibrationModel.hpp>
#include <mvc/controller/ControllerLogger.hpp>
#include "setup/MultiCameraCalibrationSetupController.hpp"
#include "operation/MultiCameraCalibrationOperationController.hpp"


MultiCameraCalibrationController::MultiCameraCalibrationController(
    MultiCameraCalibrationPage* view,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger),
    rig_(rig)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    view_ = view;

    init();
}

MultiCameraCalibrationController::~MultiCameraCalibrationController() = default;

/////////////////////////////////////////////////////

bool MultiCameraCalibrationController::setDataset(const std::vector<std::shared_ptr<EvaluatedFrameSet>>& evaluatedSets)
{
    if (model_->countSets() != 0)
    {
        const bool answer = view_->AskYesNo(
            "Providing a new working dataset will remove all the currently loaded frame sets. "
            "Do you want to proceed ? "
        );

        if (!answer)
			return false;
    }

    size_t detectedSets = 0;
    size_t badSets = 0;
    size_t detectedBoards = 0;
    size_t badBoards = 0;

    for (const auto& e : evaluatedSets)
    {
        const std::shared_ptr<DetectionFrameSetResult>& frameSetRes = e->object();

        if (!frameSetRes->isDetected())
            continue;

        ++detectedSets;

        {
            const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = frameSetRes->frameSet();

            for (const auto& [_, detRes] : frameSet)
            {
                if (!detRes->evaluatedBoard()->object()->isDetected())
                    continue;

                ++detectedBoards;

                if (detRes->evaluatedBoard()->status() == EvaluatedBoard::Status::HAS_ISSUES)
                    ++badBoards;
            }
        }

        if (e->status() == EvaluatedFrameSet::Status::HAS_ISSUES)
            ++badSets;
    }

    bool onlyGood = false;
    if (badSets > 0)
    {
        onlyGood = view_->AskYesNo(
            wxString::Format(
                "%zu of %zu detected sets have quality issues.\n"
                "%zu of %zu detected boards have quality issues.\n"
                "Keep only the %zu good sets\n"
                "and the %zu good boards?\n"
                "(No = keep all)",
                badSets, detectedSets, badBoards, detectedBoards,
                detectedSets - badSets, detectedBoards - badBoards
            ));
    }

    std::vector<std::shared_ptr<DetectionFrameSetResult>> sets;
    for (const auto& e : evaluatedSets)
    {
        const std::shared_ptr<DetectionFrameSetResult>& frameSetRes = e->object();

        if (!frameSetRes->isDetected())
            continue;

        bool pushSet = true;

        if (onlyGood)
        {
            if (e->status() != EvaluatedFrameSet::Status::HAS_ISSUES)
            {
                const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = e->object()->frameSet();

                for (const auto& [_, detRes] : frameSet)
                {
                    const std::shared_ptr<EvaluatedBoard>& evaluatedBoard = detRes->evaluatedBoard();

                    if (!evaluatedBoard->object()->isDetected())
                        continue;

                    if (evaluatedBoard->status() == EvaluatedBoard::Status::HAS_ISSUES)
                    {
                        pushSet = false;

                        break;
                    }
                }
            }
            else
            {
                pushSet = false;
            }
        }

        if (pushSet)
        {
            sets.push_back(frameSetRes);
        }
    }

    operationController_->setDataset(
        sets,
        view_->GetCalibrationSetup()->IsAutoCalibrateOnNewDatasetChecked()
    );

    view_->GoToPage(view_->GetCalibrationOperation());

    return true;
}

/////////////////////////////////////////////////////

void MultiCameraCalibrationController::init()
{
    rig_.subscribe(MSG_OBJECT_CHANGED, &MultiCameraCalibrationController::onRigChanged, this);

    model_ = MultiCameraCalibrationModel::create(
        rig_,
        std::static_pointer_cast<MessageLogger>(getLogger())
    );

    setupController_ = std::make_unique<MultiCameraCalibrationSetupController>(
        view_->GetCalibrationSetup(),
        model_,
        getLogger()
    );

    operationController_ = std::make_unique<MultiCameraCalibrationOperationController>(
        view_->GetCalibrationOperation(),
        model_,
        getLogger()
    );

    LoadSettings();

    // View Events
    view_->Bind(GUI_LOAD_SETTINGS, &MultiCameraCalibrationController::OnLoadSettings, this);
    view_->Bind(GUI_SAVE_SETTINGS, &MultiCameraCalibrationController::OnSaveSettings, this);
}

void MultiCameraCalibrationController::shutdownImpl()
{
    rig_.unsubscribe(MSG_OBJECT_CHANGED, &MultiCameraCalibrationController::onRigChanged, this);

    setupController_->shutdown();

    operationController_->shutdown();
}

//
void MultiCameraCalibrationController::LoadSettings()
{
    operationController_->loadSettings();
}

void MultiCameraCalibrationController::OnLoadSettings(wxCommandEvent& event)
{
    LoadSettings();

    event.Skip();
}

//
void MultiCameraCalibrationController::SaveSettings()
{
    operationController_->saveSettings();
}

void MultiCameraCalibrationController::OnSaveSettings(wxCommandEvent& event)
{
    SaveSettings();

    event.Skip();
}

//
void MultiCameraCalibrationController::rigChanged()
{
    MultiCameraCalibrationCamerasPanel* camerasPanel = view_->GetCalibrationOperation()->GetCamerasPanel();

    camerasPanel->RemoveAllImageDisplay();

    const Rig rig = rig_.get();
    const std::vector<std::string>& camerasIds = rig.camerasIds();

    for (const auto& id : camerasIds)
    {
        camerasPanel->AddImageDisplay(id);
    }

    camerasPanel->UseImageDisplay(rig.referenceCameraId());
    camerasPanel->ShowAll();
}

void MultiCameraCalibrationController::onRigChanged(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        rigChanged();
        });
}