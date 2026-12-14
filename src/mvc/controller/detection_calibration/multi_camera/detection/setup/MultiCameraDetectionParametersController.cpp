#include "MultiCameraDetectionParametersController.hpp"
#include <wx/app.h>
#include <UtilityFunctions.hpp>
#include <parameter/ParameterOwner.hpp>
#include <calibration/detector/PatternParametersRegistry.hpp>
#include <calibration/detector/ChessboardParametersRegistry.hpp>
#include <calibration/detector/CircleboardParametersRegistry.hpp>
#include <calibration/detector/ArucoFamilyParametersRegistry.hpp>
#include <calibration/detector/ArucoParametersRegistry.hpp>
#include <calibration/detector/CharucoParametersRegistry.hpp>
#include <calibration/detector/AprilTagParametersRegistry.hpp>
#include <mvc/controller/BaseUtility.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionSetup.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionParametersPanel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/operation/DetectionOperation.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <mvc/controller/detection_calibration/monocular/detection/setup/DetectionParametersSettings.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <shared_object/SharedObjectMessages.hpp>


static const wxString DETECTION{ "Detection" };

static const wxString DEFAULT_STRING{ " - Default" };

///////////////////////////////////////////////////////

MultiCameraDetectionParametersController::MultiCameraDetectionParametersController(
    DetectionPage* view,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<MultiCameraDetectionModel>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger),
    boardGeometry_(boardGeometry)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

    view_ = view;

	model_ = model;

	init();
}

MultiCameraDetectionParametersController::~MultiCameraDetectionParametersController() = default;

///////////////////////////////////////////////////////

void MultiCameraDetectionParametersController::loadSettings()
{
    TaskResult loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    TaskResultP<std::vector<ParameterOwner::DTO>> res = utility_->loadModelParams(settings_->getParametersPath());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        TaskResult setRes = parameterOwner->setParameters(res.getPayload());

        parameterOwner->saveParameters();

        ReloadParameters();

        updateLogs(setRes.takeLogs());
    }
}

void MultiCameraDetectionParametersController::saveSettings()
{
    TaskResult saveRes = settings_->saveSettings();

    updateLogs(saveRes.takeLogs());

    if (!saveRes.isSuccess())
        return;

    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    TaskResult res = utility_->saveModelParams(settings_->getParametersPath(), parameterOwner->getFilteredParams());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        parameterOwner->saveParameters();

        ReloadParameters();
    }
}

///////////////////////////////////////////////////////

void MultiCameraDetectionParametersController::init()
{
    detectionParametersView_ = view_->GetDetectionSetup()->GetDetectionParametersPanel();

    // Event bindings
    view_->Bind(GUI_SET_PARAM_VALUE, &MultiCameraDetectionParametersController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &MultiCameraDetectionParametersController::OnResetParam, this);
    view_->Bind(GUI_CAMERA_CHANGED, &MultiCameraDetectionParametersController::OnUINeedRefresh, this);
    view_->Bind(GUI_SHOW_ALL_DISPLAY, &MultiCameraDetectionParametersController::OnUINeedRefresh, this);

    settings_ = std::make_unique<DetectionParametersSettings>("multi_camera_detection");

    utility_ = std::make_unique<BaseUtility>();

    currBoardPattern_ = boardGeometry_.get().pattern();

    boardGeometry_.subscribe(MSG_OBJECT_CHANGED, &MultiCameraDetectionParametersController::onBoardGeometryChanged, this);

    RefreshUI();
}

void MultiCameraDetectionParametersController::shutdownImpl()
{
    boardGeometry_.unsubscribe(MSG_OBJECT_CHANGED, &MultiCameraDetectionParametersController::onBoardGeometryChanged, this);
}

void MultiCameraDetectionParametersController::ReloadParameters()
{
    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();
    if (!parameterOwner.has_value())
        return;

    // Setup detection
    {
        std::vector<std::shared_ptr<ParameterInfo>> params;

        switch (currBoardPattern_)
        {
            case BoardPattern::CHESSBOARD:
                params = parameterOwner->getFilteredParams(ChessboardParametersRegistry::CATEGORY_DETECTION);

                break;

            case BoardPattern::SYMMETRIC_CIRCLES:
            case BoardPattern::ASYMMETRIC_CIRCLES:
                params = parameterOwner->getFilteredParams(CircleboardParametersRegistry::CATEGORY_DETECTION);

                break;

            case BoardPattern::ARUCO:
                params = parameterOwner->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(parameterOwner->getFilteredParams(ArucoParametersRegistry::CATEGORY_DETECTION()), params);

                break;

            case BoardPattern::CHARUCO:
                params = parameterOwner->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(parameterOwner->getFilteredParams(ArucoParametersRegistry::CATEGORY_DETECTION()), params);
                UtilityFunctions::moveInto(parameterOwner->getFilteredParams(CharucoParametersRegistry::CATEGORY_DETECTION), params);

                break;

            case BoardPattern::APRIL_TAG:
                params = parameterOwner->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(parameterOwner->getFilteredParams(AprilTagParametersRegistry::CATEGORY_DETECTION), params);

                break;
        }

        detectionParametersView_->SetParameters(params, DetectionParametersPanel::ParameterLocation::DETECTION);

        for (const auto& p : params)
        {
            const std::string& pName = p->name();
            const std::string& pCat = p->category();

            detectionParametersView_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
        }
    }

    // Setup refine
    {
        std::vector<std::shared_ptr<ParameterInfo>> params;

        switch (currBoardPattern_)
        {
            case BoardPattern::CHESSBOARD:
                params = parameterOwner->getFilteredParams(ChessboardParametersRegistry::CATEGORY_REFINE);

                break;

            case BoardPattern::SYMMETRIC_CIRCLES: 
            case BoardPattern::ASYMMETRIC_CIRCLES:
                break;

            case BoardPattern::ARUCO:
            case BoardPattern::CHARUCO:
            case BoardPattern::APRIL_TAG:
                params = parameterOwner->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_REFINE());

                break;
        }

        detectionParametersView_->SetParameters(params, DetectionParametersPanel::ParameterLocation::REFINE);

        for (const auto& p : params)
        {
            const std::string& pName = p->name();
            const std::string& pCat = p->category();

            detectionParametersView_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
        }
    }
}

void MultiCameraDetectionParametersController::RefreshUI()
{
    CamerasPanel* camerasPanel = view_->GetDetectionOperation()->GetCamerasPanel();

    if (!camerasPanel->IsShowAll())
    {
        const wxString cameraId = camerasPanel->GetSelectedCamera();

        detectionParametersView_->UpdateDetectionLabel(DETECTION + " - " + cameraId);
    }
    else
    {
        detectionParametersView_->UpdateDetectionLabel(DETECTION + DEFAULT_STRING);
    }

    ReloadParameters();
}

std::optional<ParameterOwnerProxy> MultiCameraDetectionParametersController::getCurrentParameterOwner() const
{
    CamerasPanel* camerasPanel = view_->GetDetectionOperation()->GetCamerasPanel();
    const bool isShowAll = camerasPanel->IsShowAll();

    std::optional<ParameterOwnerProxy> parameterOwner;

    if (isShowAll)
    {
        parameterOwner = std::static_pointer_cast<ParameterOwner>(model_);
    }
    else
    {
        std::optional<DetectionModelProxy> detector = model_->getDetector(camerasPanel->GetSelectedCamera().ToStdString());

        if (detector.has_value())
            parameterOwner = detector->parameterOwner();
    }

    return parameterOwner;
}

//
void MultiCameraDetectionParametersController::EditParam(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    std::shared_ptr<ParameterInfo> param = parameterOwner->getParameter(parameterId, categoryId);
    if (!param) return;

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
        detectionParametersView_->UpdateParameter(param);
    }
    else
    {
        detectionParametersView_->MarkParameterAsDirty(parameterId, categoryId, parameterOwner->isParameterDirty(parameterId, categoryId));
    }
}

void MultiCameraDetectionParametersController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void MultiCameraDetectionParametersController::ResetParam(const ParameterEvent& event)
{
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    std::shared_ptr<ParameterInfo> param = parameterOwner->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult resetRes = parameterOwner->resetParameter(parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        detectionParametersView_->UpdateParameter(param);

        detectionParametersView_->MarkParameterAsDirty(parameterId, categoryId, parameterOwner->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.getLogs());
}

void MultiCameraDetectionParametersController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}

//
void MultiCameraDetectionParametersController::OnUINeedRefresh(wxCommandEvent& event)
{
    RefreshUI();

    event.Skip();
}

//
void MultiCameraDetectionParametersController::onBoardGeometryChanged(const Message& message)
{
    wxTheApp->CallAfter([this, message]() {
        const BoardPattern newBoardPattern = boardGeometry_.get().pattern();
        if (newBoardPattern == currBoardPattern_)
            return;

        currBoardPattern_ = newBoardPattern;

        ReloadParameters();

        updateLogsMessage(message);
        });
}