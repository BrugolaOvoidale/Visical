#include "DetectionParametersController.hpp"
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
#include <mvc/view/detection_calibration/monocular/detection/setup/DetectionParametersPanel.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include "DetectionParametersSettings.hpp"


DetectionParametersController::DetectionParametersController(
	DetectionParametersPanel* view,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::shared_ptr<ParameterOwner>& model,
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

DetectionParametersController::~DetectionParametersController() = default;

///////////////////////////////////////////////////////

void DetectionParametersController::loadSettings()
{
    TaskResult loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    TaskResultP<std::vector<ParameterOwner::DTO>> res = utility_->loadModelParams(settings_->getParametersPath());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        TaskResult setRes = model_->setParameters(res.getPayload());

        model_->saveParameters();

        ReloadParameters();

        updateLogs(setRes.takeLogs());
    }
}

void DetectionParametersController::saveSettings()
{
    TaskResult saveRes = settings_->saveSettings();

    updateLogs(saveRes.takeLogs());

    if (!saveRes.isSuccess())
        return;

    TaskResult res = utility_->saveModelParams(settings_->getParametersPath(), model_->getFilteredParams());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        model_->saveParameters();

        ReloadParameters();
    }
}

///////////////////////////////////////////////////////

void DetectionParametersController::init()
{
    // Event bindings
    view_->Bind(GUI_SET_PARAM_VALUE, &DetectionParametersController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &DetectionParametersController::OnResetParam, this);

    settings_ = std::make_unique<DetectionParametersSettings>("detection");

    utility_ = std::make_unique<BaseUtility>();

    currBoardPattern_ = boardGeometry_.get().pattern();

    boardGeometry_.subscribe(MSG_OBJECT_CHANGED, &DetectionParametersController::onBoardGeometryChanged, this);
}

void DetectionParametersController::shutdownImpl()
{
    boardGeometry_.unsubscribe(MSG_OBJECT_CHANGED, &DetectionParametersController::onBoardGeometryChanged, this);
}

void DetectionParametersController::ReloadParameters()
{
    // Setup detection
    {
        std::vector<std::shared_ptr<ParameterInfo>> params;

        switch (currBoardPattern_)
        {
            case BoardPattern::CHESSBOARD:
                params = model_->getFilteredParams(ChessboardParametersRegistry::CATEGORY_DETECTION);

                break;

            case BoardPattern::SYMMETRIC_CIRCLES:
            case BoardPattern::ASYMMETRIC_CIRCLES:
                params = model_->getFilteredParams(CircleboardParametersRegistry::CATEGORY_DETECTION);

                break;

            case BoardPattern::ARUCO:
                params = model_->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(model_->getFilteredParams(ArucoParametersRegistry::CATEGORY_DETECTION()), params);

                break;

            case BoardPattern::CHARUCO:
                params = model_->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(model_->getFilteredParams(ArucoParametersRegistry::CATEGORY_DETECTION()), params);
                UtilityFunctions::moveInto(model_->getFilteredParams(CharucoParametersRegistry::CATEGORY_DETECTION), params);

                break;

            case BoardPattern::APRIL_TAG:
                params = model_->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_DETECTION());
                UtilityFunctions::moveInto(model_->getFilteredParams(AprilTagParametersRegistry::CATEGORY_DETECTION), params);

                break;
        }

        view_->SetParameters(params, DetectionParametersPanel::ParameterLocation::DETECTION);

        for (const auto& p : params)
        {
            const std::string& pName = p->name();
            const std::string& pCat = p->category();

            view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
        }
    }

    // Setup refine
    {
        std::vector<std::shared_ptr<ParameterInfo>> params;

        switch (currBoardPattern_)
        {
            case BoardPattern::CHESSBOARD:
                params = model_->getFilteredParams(ChessboardParametersRegistry::CATEGORY_REFINE);

                break;

            case BoardPattern::SYMMETRIC_CIRCLES: 
            case BoardPattern::ASYMMETRIC_CIRCLES:
                break;

            case BoardPattern::ARUCO:
            case BoardPattern::CHARUCO:
            case BoardPattern::APRIL_TAG:
                params = model_->getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_REFINE());

                break;
        }

        view_->SetParameters(params, DetectionParametersPanel::ParameterLocation::REFINE);

        for (const auto& p : params)
        {
            const std::string& pName = p->name();
            const std::string& pCat = p->category();

            view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
        }
    }
}

//
void DetectionParametersController::EditParam(const ParameterChangedEvent& event)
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

void DetectionParametersController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void DetectionParametersController::ResetParam(const ParameterEvent& event)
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

void DetectionParametersController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}

//
void DetectionParametersController::onBoardGeometryChanged(const Message& message)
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