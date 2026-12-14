#include "SetupController.hpp"
#include <wx/app.h>
#include <UtilityFunctions.hpp>
#include <mvc/model/detection_calibration/setup/SetupModel.hpp>
#include <mvc/model/detection_calibration/setup/SetupModelMessages.hpp>
#include <mvc/model/detection_calibration/setup/CameraIntrinsicsBuilder.hpp>
#include <mvc/view/detection_calibration/setup/SetupPage.hpp>
#include <mvc/view/detection_calibration/setup/SetupPageEvents.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanel.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanelEvents.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigCameraWidgetEvents.hpp>
#include <mvc/controller/BaseUtility.hpp>
#include <calibration/CameraIntrinsicsRegistry.hpp>
#include <calibration/DistortionModelRegistry.hpp>
#include <shared_object/SharedObject.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include "SetupSettings.hpp"


SetupController::SetupController(
    SetupPage* view,
    const SharedObject<Rig>& rig,
    const std::shared_ptr<Logger>& logger)
    : BaseController(logger)
{
    if (!view)
        throw std::invalid_argument("view is nullptr");

    view_ = view;

    init(rig);
}

SetupController::~SetupController() = default;

/////////////////////////////////////////////////////

void SetupController::setRig(const std::vector<std::string>& camerasIds)
{
    if (camerasIds.empty())
        return;

    const Rig rig = model_->getRig().get();
    const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

    for (const auto& [camId, _] : calibratedCameras)
    {
        const bool found = std::find(camerasIds.begin(), camerasIds.end(), camId) != camerasIds.end();

        if (!found)
        {
            const bool answer = view_->AskYesNo(
                "New rig does not contain some camera that have been calibrated. "
                "Using this new rig will discard that cameras calibration in memory.\n"
                "Are you sure?"
            );

            if (answer)
                break;
            else
                return;
        }
    }

    std::vector<wxString> wxCamerasIds;
    wxCamerasIds.reserve(camerasIds.size());

    if (view_->GetRigPanel()->GetRigType() == RigPanel::RigType::MULTI)
        for (const auto& id : camerasIds) wxCamerasIds.push_back(id);
    else
        wxCamerasIds.push_back(camerasIds.front());

    view_->GetRigPanel()->SetCameras(wxCamerasIds);

    ReloadRig();

    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    switch (cameraIntrinsicsMode)
    {
    case CameraIntrinsics::Mode::AUTOMATIC:
        view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::AUTOMATIC);

        break;

    case CameraIntrinsics::Mode::FROM_HARDWARE:
        view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FROM_HARDWARE);

        break;

    case CameraIntrinsics::Mode::FREE:
        view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FREE);

        break;
    }

    view_->UpdateCameraIntrinsicsLabel();

    ReloadParameters();
}

/////////////////////////////////////////////////////

void SetupController::init(const SharedObject<Rig>& rig)
{
    settings_ = std::make_unique<SetupSettings>();

    utility_ = std::make_unique<BaseUtility>();

    model_ = SetupModel::create(rig);

    // Event bindings
    view_->Bind(GUI_SETUP_LOAD_CONFIG, &SetupController::OnLoadSettings, this);
    view_->Bind(GUI_SETUP_SAVE_CONFIG, &SetupController::OnSaveSettings, this);
    view_->Bind(GUI_SETUP_LOAD_MODEL_PARAMS, &SetupController::OnLoadModelConfigFile, this);
    view_->Bind(GUI_SETUP_SAVE_MODEL_PARAMS, &SetupController::OnSaveModelConfigFile, this);
    view_->Bind(GUI_SET_PARAM_VALUE, &SetupController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &SetupController::OnResetParam, this);
    view_->Bind(GUI_SELECT_CAMERA_RIG, &SetupController::OnChangeCamera, this);
    view_->Bind(GUI_AUTOMATIC_MODE, &SetupController::OnAutomaticMode, this);
    view_->Bind(GUI_FROM_HARDWARE_MODE, &SetupController::OnFromHardwareMode, this);
    view_->Bind(GUI_FREE_MODE, &SetupController::OnFreeMode, this);
    view_->Bind(GUI_ADD_CAMERA_ON_RIG, &SetupController::OnAddCamera, this);
    view_->Bind(GUI_REMOVE_CAMERA_ON_RIG, &SetupController::OnRemoveCamera, this);
    view_->Bind(GUI_CHANGE_RIG_TYPE, &SetupController::OnRigTypeChanged, this);
    view_->Bind(GUI_EDIT_CAMERA_ID, &SetupController::OnRigChanged, this);
    view_->Bind(GUI_CAMERA_REFERENCE, &SetupController::OnRigChanged, this);

    {
        LoadSettings();
    }

    {
        const std::vector<std::shared_ptr<ParameterInfo>> params = model_->getDefaultFilteredParams();
        const std::vector<std::shared_ptr<CameraIntrinsicsBuilder>> builders = model_->getAllBuilders();

        for (const auto& b : builders)
        {
            b->setParameters(params);
            b->saveParameters();
        }
    }
}

void SetupController::shutdownImpl()
{
}

void SetupController::ReloadParameters()
{
    // Camera intrinsics
    ReloadCameraIntrinsics();


    // Distortion model
    ReloadDistortionParameters();


    // Camera matrix
    ReloadCameraMatrix();
}

void SetupController::ReloadCameraIntrinsics()
{
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();
    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    std::vector<std::shared_ptr<ParameterInfo>> params;

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
            params.push_back(parameterOwner->getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true));

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:
            params.push_back(parameterOwner->getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("focal_length", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("pixel_pitch_width", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("pixel_pitch_height", CameraIntrinsicsRegistry::CATEGORY, true));

            break;

        case CameraIntrinsics::Mode::FREE:
            params.push_back(parameterOwner->getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true));

            break;
    }

    view_->SetParameters(params, SetupPage::ParameterLocation::CAMERA_INTRINSICS);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
    }
}

void SetupController::ReloadDistortionParameters()
{
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();
    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    std::vector<std::shared_ptr<ParameterInfo>> params;

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
            params.push_back(parameterOwner->getParameter("distortion_type", DistortionModelRegistry::CATEGORY, true));

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:
            params.push_back(parameterOwner->getParameter("distortion_type", DistortionModelRegistry::CATEGORY, true));

            break;

        case CameraIntrinsics::Mode::FREE:
        {
            params.push_back(parameterOwner->getParameter("distortion_type", DistortionModelRegistry::CATEGORY, true));

            const DistortionModel::Type distType = UtilityFunctions::enumFromString<DistortionModel::Type>(
                parameterOwner->getParameter("distortion_type", DistortionModelRegistry::CATEGORY)->getValue<std::string>()
            ).value();

            switch (distType)
            {
            case DistortionModel::Type::STANDARD:
                params.push_back(parameterOwner->getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true));
                break;

            case DistortionModel::Type::RATIONAL:
                params.push_back(parameterOwner->getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                break;

            case DistortionModel::Type::THIN_PRISM:
                params.push_back(parameterOwner->getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("s1", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s2", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s3", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s4", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                break;

            case DistortionModel::Type::TILTED:
                params.push_back(parameterOwner->getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true));
                params.push_back(parameterOwner->getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true));
                params.push_back(parameterOwner->getParameter("s1", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s2", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s3", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("s4", DistortionModelRegistry::CATEGORY_THIN_PRISM, true));
                params.push_back(parameterOwner->getParameter("tx", DistortionModelRegistry::CATEGORY_TILTED, true));
                params.push_back(parameterOwner->getParameter("ty", DistortionModelRegistry::CATEGORY_TILTED, true));
                break;
            }

            break;
        }
    }

    view_->SetParameters(params, SetupPage::ParameterLocation::DISTORTION_MODEL);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
    }
}

void SetupController::ReloadCameraMatrix()
{
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();
    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    std::vector<std::shared_ptr<ParameterInfo>> params;

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:

            break;

        case CameraIntrinsics::Mode::FREE:
            params.push_back(parameterOwner->getParameter("fx", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("fy", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("cx", CameraIntrinsicsRegistry::CATEGORY, true));
            params.push_back(parameterOwner->getParameter("cy", CameraIntrinsicsRegistry::CATEGORY, true));

            break;
    }

    view_->SetParameters(params, SetupPage::ParameterLocation::CAMERA_MATRIX);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
    }
}

void SetupController::ReloadRig()
{
    RigPanel* rigPanel = view_->GetRigPanel();

    std::vector<wxString> wxCameras = rigPanel->GetCameras();

    if (wxCameras.size() == 0)
    {
        rigPanel->AppendCamera(BuildPlaceholderCameraId());

        wxCameras = rigPanel->GetCameras();
    }

    wxString refCam = rigPanel->GetReferenceCamera();

    if (refCam.IsEmpty())
    {
        refCam = wxCameras.front();

        rigPanel->SetReferenceCamera(refCam);
    }

    if (rigPanel->GetRigType() == RigPanel::RigType::MULTI)
    {
        if (wxCameras.size() == 1)
        {
            rigPanel->AppendCamera(BuildPlaceholderCameraId());

            wxCameras = rigPanel->GetCameras();
        }
    }
    else
    {
        for (const auto& camId : wxCameras)
        {
            if (camId == refCam) continue;

            rigPanel->RemoveCamera(camId);
        }

        wxCameras = rigPanel->GetCameras();
    }

    std::vector<std::string> cameras;
    cameras.reserve(wxCameras.size());

    for (const auto& id : wxCameras) cameras.push_back(id.ToStdString());

    try
    {
        model_->setRig(
            refCam.ToStdString(),
            std::move(cameras)
        );
    }
    catch (const std::exception& ex)
    {
        view_->ShowError(ex.what());
    }
}

wxString SetupController::BuildPlaceholderCameraId() const
{
    //const std::vector<wxString> wxCameras = view_->GetRigPanel()->GetCameras();

    //size_t counter = 0;
    //wxString candidate;

    //do
    //{
    //    candidate = wxString::Format("cam_%zu", counter++);
    //}
    //while (std::find(wxCameras.begin(), wxCameras.end(), candidate) != wxCameras.end());


    static size_t counter = 0;

    wxString candidate = wxString::Format("cam_%zu", counter++);

    return candidate;
}

std::shared_ptr<ParameterOwner> SetupController::getCurrentParameterOwner() const
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();

    std::shared_ptr<ParameterOwner> parameterOwner =
        selectedCamera.has_value() ?
        std::static_pointer_cast<ParameterOwner>(model_->getBuilder(selectedCamera.value().ToStdString())) :
        std::static_pointer_cast<ParameterOwner>(model_);

    return parameterOwner;
}

CameraIntrinsics::Mode SetupController::getCurrentCameraIntrinsicsMode() const
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();

    CameraIntrinsics::Mode mode =
        selectedCamera.has_value() ?
        model_->getBuilder(selectedCamera.value().ToStdString())->getCameraIntrinsics().mode() :
        model_->getCameraIntrinsicsMode();

    return mode;
}

//
void SetupController::LoadSettings()
{
    TaskResultP<SetupSettings::DTO> res = settings_->loadSettings();

    updateLogs(res.takeLogs());

    if (!res.isSuccess())
        return;

    const CameraIntrinsics::Mode cameraIntrinsicsMode = res.getPayload().camIntrinsicsMode;
    model_->setCameraIntrinsicsMode(cameraIntrinsicsMode);

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::AUTOMATIC);

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FROM_HARDWARE);

            break;

        case CameraIntrinsics::Mode::FREE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FREE);

            break;
    }

    if (res.getPayload().rigType == RigPanel::RigType::MONOCULAR && 
        view_->GetRigPanel()->GetRigType() == RigPanel::RigType::MULTI)
    {
        const Rig rig = model_->getRig().get();
        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        const bool hasNonReferenceCalibratedCamera =
            std::any_of(
                calibratedCameras.begin(),
                calibratedCameras.end(),
                [&](const auto& pair)
                {
                    return pair.first != rig.referenceCameraId();
                }
            );

        if (hasNonReferenceCalibratedCamera)
        {
            const bool answer = view_->AskYesNo(
                "Changing rig type will remove every camera except the reference. "
                "Since this rig has some calibrated cameras, this action will discard them.\n"
                "Are you sure?"
            );

            if (answer)
            {
                view_->GetRigPanel()->SetRigType(RigPanel::RigType::MONOCULAR);

                ReloadRig();
            }
        }
    }
    else
    {
        view_->GetRigPanel()->SetRigType(res.getPayload().rigType);

        ReloadRig();
    }

    doLoadModelConfigFile(settings_->getParametersPath());
}

void SetupController::OnLoadSettings(const wxCommandEvent& event)
{
    LoadSettings();
}

//
void SetupController::SaveSettings()
{
    const Rig rig = model_->getRig().get();

    SetupSettings::DTO data;
    data.camIntrinsicsMode = model_->getCameraIntrinsicsMode();
    data.rigType = view_->GetRigPanel()->GetRigType();

    TaskResult res = settings_->saveSettings(data);

    doSaveModelConfigFile(settings_->getParametersPath());

    updateLogs(res.takeLogs());
}

void SetupController::OnSaveSettings(const wxCommandEvent& event)
{
    SaveSettings();
}

//
void SetupController::doLoadModelConfigFile(const std::string& filePath)
{
    TaskResultP<std::vector<ParameterOwner::DTO>> res = utility_->loadModelParams(filePath);

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();

        settings_->setParametersPath(filePath);

        TaskResult setRes = parameterOwner->setParameters(res.takePayload());

        parameterOwner->saveParameters();

        ReloadParameters();

        updateLogs(setRes.takeLogs());
    }
}

void SetupController::LoadModelConfigFile()
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();
    wxString message = "Load setup parameters from .json File";
    if (selectedCamera.has_value()) message += " for camera " + selectedCamera.value();
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->OpenFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doLoadModelConfigFile(wxFilePath.value().ToStdString());
}

void SetupController::OnLoadModelConfigFile(const wxCommandEvent& event)
{
    LoadModelConfigFile();
}

//
void SetupController::doSaveModelConfigFile(const std::string& filePath)
{
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();
    TaskResult res = utility_->saveModelParams(filePath, parameterOwner->getFilteredParams());

    if (res.isSuccess())
    {
        parameterOwner->saveParameters();

        settings_->setParametersPath(filePath);

        ReloadParameters();
    }

    updateLogs(res.takeLogs());
}

void SetupController::SaveModelConfigFile()
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();
    wxString message = "Save setup parameters to .json File";
    if (selectedCamera.has_value()) message += " for camera " + selectedCamera.value();
    wxString wildCard = "JSON files (*.json;*.txt)|*.json;*.txt";

    std::optional<wxString> wxFilePath = view_->SaveFileDialog(message, wildCard);
    if (!wxFilePath.has_value())
        return; // user canceled save dialog

    doSaveModelConfigFile(wxFilePath.value().ToStdString());
}

void SetupController::OnSaveModelConfigFile(const wxCommandEvent& event)
{
    SaveModelConfigFile();
}

//
void SetupController::EditParam(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    const std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();

    std::shared_ptr<ParameterInfo> param = parameterOwner->getParameter(parameterId, categoryId);
    if (!param) return;


    if (selectedCamera.has_value())
    {
        const std::string cameraId = selectedCamera.value().ToStdString();

        const Rig rig = model_->getRig().get();

        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        if (calibratedCameras.contains(cameraId))
        {
            const bool answer = view_->AskYesNo(
                wxString::Format(
                    "Camera '%s' has been calibrated, but now trying "
                    "to change its parameter. This action will discard that camera "
                    "calibration in memory.\n"
                    "Are you sure?",
                    selectedCamera.value()
                ));

            if (!answer)
            {
                view_->UpdateParameter(param);

                return;
            }
        }
    }


    TaskResult setRes;
    if (auto* stringVal = std::get_if<wxString>(&value))
    {
        setRes = parameterOwner->setParameter(
            parameterId,
            categoryId,
            (*stringVal).ToStdString()
        );
    }
    else if (auto* intVal = std::get_if<int>(&value))
    {
        setRes = parameterOwner->setParameter(
            parameterId,
            categoryId,
            *intVal
        );
    }
    else if (auto* doubleVal = std::get_if<double>(&value))
    {
        setRes = parameterOwner->setParameter(
            parameterId,
            categoryId,
            *doubleVal
        );
    }
    else if (auto* boolVal = std::get_if<bool>(&value))
    {
        setRes = parameterOwner->setParameter(
            parameterId,
            categoryId,
            *boolVal
        );
    }
    else
    {
        setRes = parameterOwner->executeCommand(
            parameterId,
            categoryId
        );
    }

    if (!setRes.isSuccess())
    {
        view_->UpdateParameter(param);
    }
    else
    {
        view_->MarkParameterAsDirty(parameterId, categoryId, parameterOwner->isParameterDirty(parameterId, categoryId));

        if (parameterId == "distortion_type" && categoryId == DistortionModelRegistry::CATEGORY)
            ReloadDistortionParameters();
    }
}

void SetupController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void SetupController::ResetParam(const ParameterEvent& event)
{
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    const std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();
    std::shared_ptr<ParameterOwner> parameterOwner = getCurrentParameterOwner();

    std::shared_ptr<ParameterInfo> param = parameterOwner->getParameter(parameterId, categoryId);
    if (!param) return;


    if (selectedCamera.has_value())
    {
        const std::string cameraId = selectedCamera.value().ToStdString();

        const Rig rig = model_->getRig().get();

        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        if (calibratedCameras.contains(cameraId))
        {
            const bool answer = view_->AskYesNo(
                wxString::Format(
                    "Camera '%s' has been calibrated, but now trying "
                    "to change its parameter. This action will discard that camera "
                    "calibration in memory.\n"
                    "Are you sure?",
                    selectedCamera.value()
                ));

            if (!answer)
            {
                view_->UpdateParameter(param);

                return;
            }
        }
    }


    TaskResult resetRes = parameterOwner->resetParameter(parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        view_->UpdateParameter(param);

        view_->MarkParameterAsDirty(parameterId, categoryId, parameterOwner->isParameterDirty(parameterId, categoryId));

        if (parameterId == "distortion_type" && categoryId == DistortionModelRegistry::CATEGORY)
            ReloadDistortionParameters();
    }

    updateLogs(resetRes.getLogs());
}

void SetupController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}

//
void SetupController::ChangeCamera(const wxCommandEvent& event)
{
    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::AUTOMATIC);

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FROM_HARDWARE);

            break;

        case CameraIntrinsics::Mode::FREE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FREE);

            break;
    }

    view_->UpdateCameraIntrinsicsLabel();

    ReloadCameraIntrinsics();

    ReloadDistortionParameters();
}

void SetupController::OnChangeCamera(const wxCommandEvent& event)
{
    ChangeCamera(event);
}

//
void SetupController::AutomaticMode(const wxCommandEvent& event)
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();

    if (selectedCamera.has_value())
    {
        const std::string cameraId = selectedCamera.value().ToStdString();

        const Rig rig = model_->getRig().get();

        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        if (calibratedCameras.contains(cameraId))
        {
            const bool answer = view_->AskYesNo(
                wxString::Format(
                    "Camera '%s' has been calibrated, but now trying "
                    "to change its parameter. This action will discard that camera "
                    "calibration in memory.\n"
                    "Are you sure?",
                    selectedCamera.value()
                ));

            if (!answer)
            {
                view_->SetCameraIntrinsicsMode(view_->GetCameraIntrinsicsMode());

                return;
            }
        }

        std::shared_ptr<CameraIntrinsicsBuilder> builder = model_->getBuilder(selectedCamera.value().ToStdString());

        TaskResult res = builder->automaticMode();

        updateLogs(res.getLogs());
    }
    else
    {
        model_->setCameraIntrinsicsMode(CameraIntrinsics::Mode::AUTOMATIC);
    }

    view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::AUTOMATIC);

    ReloadCameraIntrinsics();

    ReloadDistortionParameters();
}

void SetupController::OnAutomaticMode(const wxCommandEvent& event)
{
    AutomaticMode(event);
}

//
void SetupController::FromHardwareMode(const wxCommandEvent& event)
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();

    if (selectedCamera.has_value())
    {
        const std::string cameraId = selectedCamera.value().ToStdString();

        const Rig rig = model_->getRig().get();

        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        if (calibratedCameras.contains(cameraId))
        {
            const bool answer = view_->AskYesNo(
                wxString::Format(
                    "Camera '%s' has been calibrated, but now trying "
                    "to change its parameter. This action will discard that camera "
                    "calibration in memory.\n"
                    "Are you sure?",
                    selectedCamera.value()
                ));

            if (!answer)
            {
                view_->SetCameraIntrinsicsMode(view_->GetCameraIntrinsicsMode());

                return;
            }
        }

        std::shared_ptr<CameraIntrinsicsBuilder> builder = model_->getBuilder(selectedCamera.value().ToStdString());

        TaskResult res = builder->fromHardwareMode();

        updateLogs(res.getLogs());
    }
    else
    {
        model_->setCameraIntrinsicsMode(CameraIntrinsics::Mode::FROM_HARDWARE);
    }

    view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FROM_HARDWARE);

    ReloadCameraIntrinsics();

    ReloadDistortionParameters();
}

void SetupController::OnFromHardwareMode(const wxCommandEvent& event)
{
    FromHardwareMode(event);
}

//
void SetupController::FreeMode(const wxCommandEvent& event)
{
    std::optional<wxString> selectedCamera = view_->GetRigPanel()->GetSelectedCamera();

    if (selectedCamera.has_value())
    {
        const std::string cameraId = selectedCamera.value().ToStdString();

        const Rig rig = model_->getRig().get();

        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        if (calibratedCameras.contains(cameraId))
        {
            const bool answer = view_->AskYesNo(
                wxString::Format(
                    "Camera '%s' has been calibrated, but now trying "
                    "to change its parameter. This action will discard that camera "
                    "calibration in memory.\n"
                    "Are you sure?",
                    selectedCamera.value()
                ));

            if (!answer)
            {
                view_->SetCameraIntrinsicsMode(view_->GetCameraIntrinsicsMode());

                return;
            }
        }

        std::shared_ptr<CameraIntrinsicsBuilder> builder = model_->getBuilder(selectedCamera.value().ToStdString());

        TaskResult res = builder->freeMode();

        updateLogs(res.getLogs());
    }
    else
    {
        model_->setCameraIntrinsicsMode(CameraIntrinsics::Mode::FREE);
    }

    view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FREE);

    ReloadParameters();
}

void SetupController::OnFreeMode(const wxCommandEvent& event)
{
    FreeMode(event);
}

//
void SetupController::OnAddCamera(const wxCommandEvent& event)
{
    view_->GetRigPanel()->AppendCamera(BuildPlaceholderCameraId());

    ReloadRig();
}

//
void SetupController::OnRemoveCamera(const wxCommandEvent& event)
{
    const wxString& wxCameraId = event.GetString();

    const Rig rig = model_->getRig().get();

    if (rig.calibratedCameras().contains(wxCameraId.ToStdString()))
    {
        const bool answer = view_->AskYesNo(
            "Camera " + wxCameraId + " has been calibrated. "
            "Removing it from the rig will discard its calibration in memory.\n"
            "Are you sure?"
        );

        if (!answer)
            return;
    }

    view_->GetRigPanel()->RemoveCamera(wxCameraId);

    ReloadRig();

    const CameraIntrinsics::Mode cameraIntrinsicsMode = getCurrentCameraIntrinsicsMode();

    switch (cameraIntrinsicsMode)
    {
        case CameraIntrinsics::Mode::AUTOMATIC:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::AUTOMATIC);

            break;

        case CameraIntrinsics::Mode::FROM_HARDWARE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FROM_HARDWARE);

            break;

        case CameraIntrinsics::Mode::FREE:
            view_->SetCameraIntrinsicsMode(SetupPage::CameraIntrinsicsMode::FREE);

            break;
    }

    view_->UpdateCameraIntrinsicsLabel();

    ReloadParameters();
}

//
void SetupController::OnRigTypeChanged(const wxCommandEvent& event)
{
    if (view_->GetRigPanel()->GetRigType() == RigPanel::RigType::MONOCULAR)
    {
        const Rig rig = model_->getRig().get();
        const std::unordered_map<std::string, EvaluatedCalibratedCamera>& calibratedCameras = rig.calibratedCameras();

        const bool hasNonReferenceCalibratedCamera =
            std::any_of(
                calibratedCameras.begin(),
                calibratedCameras.end(),
                [&](const auto& pair)
                {
                    return pair.first != rig.referenceCameraId();
                }
            );

        if (hasNonReferenceCalibratedCamera)
        {
            const bool answer = view_->AskYesNo(
                "Changing rig type will remove every camera except the reference. "
                "Since this rig has some calibrated cameras, this action will discard them.\n"
                "Are you sure?"
            );

            if (!answer)
            {
                view_->GetRigPanel()->SetRigType(RigPanel::RigType::MULTI);

                return;
            }
        }
    }

    ReloadRig();
}

//
void SetupController::OnRigChanged(const wxCommandEvent& event)
{
    ReloadRig();
}
