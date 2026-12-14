#include "CalibrationWorkflow.hpp"
#include <wx/app.h>
#include <camera_manager/CameraManager.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <calibration/detector/ChessboardParameters.hpp>
#include <mvc/view/detection_calibration/CalibrationWorkflowView.hpp>
#include <mvc/view/detection_calibration/setup/SetupPage.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanel.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanelEvents.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigCameraWidgetEvents.hpp>
#include <mvc/view/detection_calibration/monocular/MonocularPage.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetupEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionDatasetPanel.hpp>
#include <mvc/view/detection_calibration/multi_camera/MultiCameraPage.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>
#include "setup/SetupController.hpp"
#include "monocular/MonocularController.hpp"
#include "multi_camera/MultiCameraController.hpp"


CalibrationWorkflow::CalibrationWorkflow(
    CalibrationWorkflowView* view,
    const std::shared_ptr<CameraManager>& cameraManager,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    if (!cameraManager)
        throw std::invalid_argument("cameraManager is nullptr");

    view_ = view;

    init(cameraManager);
}

CalibrationWorkflow::~CalibrationWorkflow() = default;

/////////////////////////////////////////////////////

void CalibrationWorkflow::setRig(const std::vector<std::string>& camerasIds)
{
    setupController_->setRig(camerasIds);
}

/////////////////////////////////////////////////////

void CalibrationWorkflow::init(const std::shared_ptr<CameraManager>& cameraManager)
{
    rig_ = std::make_unique<SharedObject<Rig>>(
        Rig::multi(
            "cam_0",
            { 
                { "cam_0", CameraIntrinsics::automatic(100, 100, DistortionModel::Type::STANDARD) },
                { "cam_1", CameraIntrinsics::automatic(100, 100, DistortionModel::Type::STANDARD) }
            }
        )
    );

    // Messages
    rig_->subscribe(MSG_OBJECT_CHANGED, &CalibrationWorkflow::onRigChanged, this);

    RigTypeChanged();

    multiCameraController_ = std::make_unique<MultiCameraController>(
        view_->GetMultiCameraPage(),
        cameraManager,
        *rig_,
        getLogger()
    );

    SetupPage* setupPage = view_->GetSetupPage();

    setupController_ = std::make_unique<SetupController>(
        setupPage,
        *rig_,
        getLogger()
    );

    setupPage->Bind(GUI_EDIT_CAMERA_ID, &CalibrationWorkflow::OnEditedCameraId, this);
    setupPage->Bind(GUI_REMOVE_CAMERA_ON_RIG, &CalibrationWorkflow::OnRemoveCamera, this);
    setupPage->Bind(GUI_CHANGE_RIG_TYPE, &CalibrationWorkflow::OnRigTypeChanged, this);

    monocularController_ = std::make_unique<MonocularController>(
        view_->GetMonocularPage(),
        cameraManager,
        *rig_,
        getLogger()
    );
}

void CalibrationWorkflow::shutdownImpl()
{
    rig_->unsubscribe(MSG_OBJECT_CHANGED, &CalibrationWorkflow::onRigChanged, this);

    setupController_->shutdown();

    monocularController_->shutdown();

    multiCameraController_->shutdown();
}

void CalibrationWorkflow::RigTypeChanged()
{
    const Rig rig = rig_->get();

    CamerasPanel* camerasPanel = view_->GetMonocularPage()->GetDetectionPage()->GetDetectionOperation()->GetCamerasPanel();

    const wxString selCamera = camerasPanel->GetSelectedCamera();
    camerasPanel->RemoveAllCameras();
    camerasPanel->RemoveAllImageDisplay();

    std::vector<std::string> cameras = rig.camerasIds();

    for (const auto& c : cameras)
    {
        camerasPanel->AddCamera(c);
    }

    camerasPanel->SelectCamera(rig.referenceCameraId());
    camerasPanel->AddImageDisplay(rig.referenceCameraId());
    camerasPanel->UseImageDisplay(rig.referenceCameraId());

    if (rig.type() == Rig::Type::MONOCULAR)
    {
        view_->DisablePage(
            view_->GetMultiCameraPage(),
            "Multi-camera calibration is disabled in Monocular mode."
        );
    }
    else
    {
        view_->EnablePage(view_->GetMultiCameraPage());

        for (const auto& id : cameras)
        {
            if (id == selCamera)
            {
                camerasPanel->SelectCamera(selCamera);
                camerasPanel->UseImageDisplay(selCamera);

                break;
            }
        }
    }

    camerasPanel->RefreshDisplay();
}

//
bool CalibrationWorkflow::EditedCameraId(const wxCommandEvent& event)
{
    DetectionOperation* detectionOperation = view_->GetMonocularPage()->
        GetDetectionPage()->
        GetDetectionOperation();

    const DetectionDatasetPanel::DatasetStatus& datasetStatus = detectionOperation->
        GetDatasetPanel()->
        GetDatasetStatus();

    if (datasetStatus.total == 0)
        return true;

    RigPanel* rigPanel = view_->GetSetupPage()->GetRigPanel();

    const wxString detectionCamera = detectionOperation->
        GetCamerasPanel()->
        GetSelectedCamera();

    std::vector<wxString> wxCameras = rigPanel->GetCameras();

    const bool found = std::find(wxCameras.begin(), wxCameras.end(), detectionCamera) != wxCameras.end();

    if (found)
        return true;

    const bool answer = view_->AskYesNo(
        wxString::Format(
            "Camera %s currently has an active monocular session. "
            "Removing it from the rig will discard its session in memory.\n"
            "Are you sure?",
            detectionCamera
    ));

    if (!answer)
    {
        const wxString& newCameraId = event.GetString();

        for (size_t i = 0; i < wxCameras.size(); ++i)
        {
            if (wxCameras[i] == newCameraId)
            {
                wxCameras[i] = detectionCamera;

                break;
            }
        }

        wxTheApp->CallAfter([rigPanel, wxCameras = std::move(wxCameras)]() {
            const wxString refCamera = rigPanel->GetReferenceCamera();

            rigPanel->SetCameras(wxCameras);
            rigPanel->SetReferenceCamera(refCamera);
            });
    }

    return answer;
}

void CalibrationWorkflow::OnEditedCameraId(wxCommandEvent& event)
{
    const bool shouldSkip = EditedCameraId(event);

    if (shouldSkip)
        event.Skip();
}

//
bool CalibrationWorkflow::RemoveCamera(const wxCommandEvent& event)
{
    DetectionOperation* detectionOperation = view_->GetMonocularPage()->
        GetDetectionPage()->
        GetDetectionOperation();

    const DetectionDatasetPanel::DatasetStatus& datasetStatus = detectionOperation->
        GetDatasetPanel()->
        GetDatasetStatus();

    if (datasetStatus.total == 0)
        return true;

    const wxString detectionCamera = detectionOperation->
        GetCamerasPanel()->
        GetSelectedCamera();
    const wxString& toRemoveCamera = event.GetString();

    if (detectionCamera != toRemoveCamera)
        return true;

    const bool answer = view_->AskYesNo(
        wxString::Format(
            "Camera %s currently has an active monocular session. "
            "Removing it from the rig will discard its session in memory.\n"
            "Are you sure?",
            detectionCamera
    ));

    return answer;
}

void CalibrationWorkflow::OnRemoveCamera(wxCommandEvent& event)
{
    const bool shouldSkip = RemoveCamera(event);

    if (shouldSkip)
        event.Skip();
}

//
bool CalibrationWorkflow::RigTypeChanged(const wxCommandEvent& event)
{
    RigPanel* rigPanel = view_->GetSetupPage()->GetRigPanel();

    if (rigPanel->GetRigType() == RigPanel::RigType::MULTI)
        return true;

    DetectionOperation* detectionOperation = view_->GetMonocularPage()->
        GetDetectionPage()->
        GetDetectionOperation();

    const DetectionDatasetPanel::DatasetStatus& datasetStatus = detectionOperation->
        GetDatasetPanel()->
        GetDatasetStatus();

    if (datasetStatus.total == 0)
        return true;

    const wxString detectionCamera = detectionOperation->
        GetCamerasPanel()->
        GetSelectedCamera();
    const wxString& refCamera = rigPanel->GetReferenceCamera();

    if (detectionCamera == refCamera)
        return true;

    const bool answer = view_->AskYesNo(
        wxString::Format(
            "Changing rig type to monocualar will remove every camera except the reference camera. "
            "Since camera %s has an active monocular session, but it is not the reference, "
            "this action will discard its session in memory.\n"
            "Are you sure?",
            detectionCamera
    ));

    if (!answer)
        rigPanel->SetRigType(RigPanel::RigType::MULTI);

    return answer;
}

void CalibrationWorkflow::OnRigTypeChanged(wxCommandEvent& event)
{
    const bool shouldSkip = RigTypeChanged(event);

    if (shouldSkip)
        event.Skip();
}

//
void CalibrationWorkflow::onRigChanged(const Message& message)
{
    wxTheApp->CallAfter([this]() {
        RigTypeChanged();
        });
}