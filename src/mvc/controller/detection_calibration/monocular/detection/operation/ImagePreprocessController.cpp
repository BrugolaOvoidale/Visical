#include "ImagePreprocessController.hpp"
#include <parameter/ParameterOwner.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModelRegistry.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <mvc/view/detection_calibration/monocular/detection/image_preprocess/ImagePreprocess.hpp>


ImagePreprocessController::ImagePreprocessController(
    const std::shared_ptr<ParameterOwner>& model,
	const std::shared_ptr<Logger>& logger)
	: BaseController(logger)
{
	if (!model)
		throw std::invalid_argument("model is nullptr");

	model_ = model;

	init();
}

ImagePreprocessController::~ImagePreprocessController() = default;

///////////////////////////////////////////////////////

void ImagePreprocessController::OpenView() const
{
    view_->Open();
}

void ImagePreprocessController::ReloadParameters()
{
    std::vector<std::shared_ptr<ParameterInfo>> params = model_->getFilteredParams(DetectionModelRegistry::CATEGORY_PRE_PROC);

    view_->SetParameters(
        params,
        ImagePreprocess::ParameterLocation::PRE_PROCESSING
    );

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
    }
}

///////////////////////////////////////////////////////

void ImagePreprocessController::init()
{
    view_ = new ImagePreprocess(nullptr, "Preprocess parameters");

    ReloadParameters();

    // Event bindings
    view_->Bind(GUI_SET_PARAM_VALUE, &ImagePreprocessController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &ImagePreprocessController::OnResetParam, this);
}

void ImagePreprocessController::shutdownImpl()
{
    view_->Close(true);
}


//
void ImagePreprocessController::EditParam(const ParameterChangedEvent& event)
{
    const ParameterChangedEvent::Value& value = event.GetValue();
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<ParameterInfo> param = model_->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult setRes;
    if (auto* stringVal = std::get_if<wxString>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            (*stringVal).ToStdString()
        );
    }
    else if (auto* intVal = std::get_if<int>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *intVal
        );
    }
    else if (auto* doubleVal = std::get_if<double>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *doubleVal
        );
    }
    else if (auto* boolVal = std::get_if<bool>(&value))
    {
        setRes = model_->setParameter(
            parameterId,
            categoryId,
            *boolVal
        );
    }
    else
    {
        setRes = model_->executeCommand(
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
        view_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }
}

void ImagePreprocessController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);
}

//
void ImagePreprocessController::ResetParam(const ParameterEvent& event)
{
    const std::string parameterId = event.GetParameterId().ToStdString();
    const std::string categoryId = event.GetCategoryId().ToStdString();

    std::shared_ptr<ParameterInfo> param = model_->getParameter(parameterId, categoryId);
    if (!param) return;

    TaskResult resetRes = model_->resetParameter(parameterId, categoryId);

    if (resetRes.isSuccess())
    {
        view_->UpdateParameter(param);

        view_->MarkParameterAsDirty(parameterId, categoryId, model_->isParameterDirty(parameterId, categoryId));
    }

    updateLogs(resetRes.getLogs());
}

void ImagePreprocessController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
}