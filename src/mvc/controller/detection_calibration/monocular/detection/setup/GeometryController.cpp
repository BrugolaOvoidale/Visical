#include "GeometryController.hpp"
#include <wx/app.h>
#include <UtilityFunctions.hpp>
#include <calibration/detector/PatternParametersRegistry.hpp>
#include <calibration/detector/ChessboardParametersRegistry.hpp>
#include <calibration/detector/CircleboardParametersRegistry.hpp>
#include <calibration/detector/ArucoFamilyParametersRegistry.hpp>
#include <calibration/detector/ArucoParametersRegistry.hpp>
#include <calibration/detector/CharucoParametersRegistry.hpp>
#include <calibration/detector/AprilTagParametersRegistry.hpp>
#include <mvc/model/detection_calibration/monocular/detection/setup/BoardGeometryModel.hpp>
#include <mvc/controller/BaseUtility.hpp>
#include <mvc/view/detection_calibration/monocular/detection/setup/GeometryPanel.hpp>
#include <gui_elements/parameter/ParameterWidgetEvents.hpp>
#include <shared_object/SharedObjectMessages.hpp>
#include "GeometrySettings.hpp"


GeometryController::GeometryController(
	GeometryPanel* view,
    const SharedObject<BoardGeometryConfiguration>& boardGeometry,
    const std::string& moduleDir,
    const std::shared_ptr<Logger>& logger)
	: BaseController(logger),
    boardGeometry_(boardGeometry)
{
	if (!view)
		throw std::invalid_argument("view is nullptr");

	view_ = view;

	init(moduleDir);
}

GeometryController::~GeometryController() = default;

///////////////////////////////////////////////////////

void GeometryController::loadSettings()
{
    TaskResult loadRes = settings_->loadSettings();

    updateLogs(loadRes.takeLogs());

    if (!loadRes.isSuccess())
        return;

    TaskResultP<std::vector<BoardGeometryModel::DTO>> res = utility_->loadModelParams(settings_->getParametersPath());

    updateLogs(res.takeLogs());

    if (res.isSuccess())
    {
        TaskResult setRes = model_->setParameters(res.getPayload());

        model_->saveParameters();

        ReloadParameters();

        updateLogs(setRes.takeLogs());
    }
}

void GeometryController::saveSettings()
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

void GeometryController::init(const std::string& moduleDir)
{
    // Model
    model_ = BoardGeometryModel::create(boardGeometry_);

    // Event bindings
    view_->Bind(GUI_SET_PARAM_VALUE, &GeometryController::OnEditParam, this);
    view_->Bind(GUI_RESET_PARAM, &GeometryController::OnResetParam, this);

    settings_ = std::make_unique<GeometrySettings>(moduleDir);

    utility_ = std::make_unique<BaseUtility>();

    currBoardPattern_ = boardGeometry_.get().pattern();

    boardGeometry_.subscribe(MSG_OBJECT_CHANGED, &GeometryController::onBoardGeometryChanged, this);
}

void GeometryController::shutdownImpl()
{
    boardGeometry_.unsubscribe(MSG_OBJECT_CHANGED, &GeometryController::onBoardGeometryChanged, this);
}

void GeometryController::ReloadParameters()
{
    // Pattern params
    ReloadPatternParameters();


    // Board geometry
    ReloadBoardGeometryParameters();
}

void GeometryController::ReloadPatternParameters()
{
    const std::vector<std::shared_ptr<ParameterInfo>> params = model_->getPatternParameters();

    view_->SetParameters(params, GeometryPanel::ParameterLocation::PATTERN_PARAMS);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
    }
}

void GeometryController::ReloadBoardGeometryParameters()
{
    const std::vector<std::shared_ptr<ParameterInfo>> params = model_->getBoardGeometryParameters();

    view_->SetParameters(params, GeometryPanel::ParameterLocation::PATTERN_GEOMETRY);

    for (const auto& p : params)
    {
        const std::string& pName = p->name();
        const std::string& pCat = p->category();

        view_->MarkParameterAsDirty(pName, pCat, model_->isParameterDirty(pName, pCat));
    }
}

//
void GeometryController::EditParam(const ParameterChangedEvent& event)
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

void GeometryController::OnEditParam(ParameterChangedEvent& event)
{
    EditParam(event);

    event.Skip();
}

//
void GeometryController::ResetParam(const ParameterEvent& event)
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

void GeometryController::OnResetParam(ParameterEvent& event)
{
    ResetParam(event);
    event.Skip();
}

//
void GeometryController::onBoardGeometryChanged(const Message& message)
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