#include "MultiCameraImagePreprocessController.hpp"
#include <parameter/ParameterOwner.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModelRegistry.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/MultiCameraDetectionModel.hpp>
#include <mvc/view/detection_calibration/monocular/detection/image_preprocess/ImagePreprocess.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanel.hpp>
#include <mvc/view/detection_calibration/common/cameras_panel/CamerasPanelEvents.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>


MultiCameraImagePreprocessController::MultiCameraImagePreprocessController(
    CamerasPanel* camerasPanel,
    const std::shared_ptr<MultiCameraDetectionModel>& model,
    const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!camerasPanel)
		throw std::invalid_argument("camerasPanel is nullptr");

	if (!model)
		throw std::invalid_argument("model is nullptr");

    camerasPanel_ = camerasPanel;

	model_ = model;

	init();
}

MultiCameraImagePreprocessController::~MultiCameraImagePreprocessController() = default;

///////////////////////////////////////////////////////

void MultiCameraImagePreprocessController::OpenView() const
{
    imagePreprocessView_->Open();
}

void MultiCameraImagePreprocessController::ReloadParameters()
{
    const bool isShowAll = camerasPanel_->IsShowAll();

    imagePreprocessView_->SetTitle(
        wxString::Format(
            "Preprocess parameters - %s",
            isShowAll ? "Default" : camerasPanel_->GetSelectedCamera()
        ));

    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    std::vector<std::shared_ptr<ParameterInfo>> params = parameterOwner->getFilteredParams(DetectionModelRegistry::CATEGORY_PRE_PROC);

    imagePreprocessView_->SetParameters(
        params,
        ImagePreprocess::ParameterLocation::PRE_PROCESSING
    );

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        imagePreprocessView_->MarkParameterAsDirty(pName, pCat, parameterOwner->isParameterDirty(pName, pCat));
    }
}

///////////////////////////////////////////////////////

void MultiCameraImagePreprocessController::init()
{
    imagePreprocessView_ = new ImagePreprocess(nullptr, "Preprocess parameters");

    ReloadParameters();

    // Event bindings
    imagePreprocessView_->Bind(GUI_SET_PARAM_VALUE, &MultiCameraImagePreprocessController::OnEditParam, this);
    imagePreprocessView_->Bind(GUI_RESET_PARAM, &MultiCameraImagePreprocessController::OnResetParam, this);

    camerasPanel_->Bind(GUI_SHOW_ALL_DISPLAY, &MultiCameraImagePreprocessController::OnUINeedRefresh, this);
    camerasPanel_->Bind(GUI_CAMERA_CHANGED, &MultiCameraImagePreprocessController::OnUINeedRefresh, this);
}

void MultiCameraImagePreprocessController::shutdownImpl()
{
    imagePreprocessView_->Close(true);
}

std::optional<ParameterOwnerProxy> MultiCameraImagePreprocessController::getCurrentParameterOwner() const
{
    const bool isShowAll = camerasPanel_->IsShowAll();

    std::optional<ParameterOwnerProxy> parameterOwner;

    if (isShowAll)
    {
        parameterOwner = std::static_pointer_cast<ParameterOwner>(model_);
    }
    else
    {
        std::optional<DetectionModelProxy> detector = model_->getDetector(camerasPanel_->GetSelectedCamera().ToStdString());

        if (detector.has_value())
            parameterOwner = detector->parameterOwner();
    }

    return parameterOwner;
}

//
void MultiCameraImagePreprocessController::EditParam(const ParameterChangedEvent& event)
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
        imagePreprocessView_->UpdateParameter(param);
    }
    else
    {
        imagePreprocessView_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }
}

void MultiCameraImagePreprocessController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);
}

//
void MultiCameraImagePreprocessController::ResetParam(const ParameterEvent& event)
{
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();
    std::optional<ParameterOwnerProxy> parameterOwner = getCurrentParameterOwner();

    std::shared_ptr<ParameterInfo> param = parameterOwner->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult resetRes = parameterOwner->resetParameter(parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        imagePreprocessView_->UpdateParameter(param);

        imagePreprocessView_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.getLogs());
}

void MultiCameraImagePreprocessController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
}

//
void MultiCameraImagePreprocessController::OnUINeedRefresh(wxCommandEvent& event)
{
    ReloadParameters();

    event.Skip();
}