#include "BoardGeometryModel.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/detector/PatternParameters.hpp>
#include <calibration/detector/ChessboardParameters.hpp>
#include <calibration/detector/CircleboardParameters.hpp>
#include <calibration/detector/ArucoParameters.hpp>
#include <calibration/detector/CharucoParameters.hpp>
#include <calibration/detector/AprilTagParameters.hpp>
#include <calibration/detector/PatternParametersRegistry.hpp>
#include <calibration/detector/ChessboardParametersRegistry.hpp>
#include <calibration/detector/CircleboardParametersRegistry.hpp>
#include <calibration/detector/ArucoFamilyParametersRegistry.hpp>
#include <calibration/detector/ArucoParametersRegistry.hpp>
#include <calibration/detector/CharucoParametersRegistry.hpp>
#include <calibration/detector/AprilTagParametersRegistry.hpp>


BoardGeometryModel::BoardGeometryModel(const SharedObject<BoardGeometryConfiguration>& boardGeometry)
	: boardGeometry_(boardGeometry)
{
	init();

	buildBoardGeometry();
}

///////////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<BoardGeometryModel> BoardGeometryModel::create(const SharedObject<BoardGeometryConfiguration>& boardGeometry)
{
	struct Enabler : BoardGeometryModel
	{
		Enabler(const SharedObject<BoardGeometryConfiguration>& boardGeometry)
			: BoardGeometryModel(boardGeometry)
		{
		}
	};

	return std::make_shared<Enabler>(boardGeometry);
}

TaskResult BoardGeometryModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    const std::string& value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		if (paramId == "pattern_type")
		{
			patternTypeChanged();
		}

		buildBoardGeometry();
	}

    return setRes;
}

TaskResult BoardGeometryModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    int value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		if (paramId == "pattern_type")
		{
			patternTypeChanged();
		}

		buildBoardGeometry();
	}

	return setRes;
}

TaskResult BoardGeometryModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    double value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildBoardGeometry();
	}

	return setRes;
}

TaskResult BoardGeometryModel::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildBoardGeometry();
	}

	return setRes;
}

TaskResult BoardGeometryModel::setParameter(
	const std::string& paramId,
	const std::string& categoryId,
	const std::variant<std::monostate, std::string, int, double, bool>& value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		if (paramId == "pattern_type")
		{
			patternTypeChanged();
		}

		buildBoardGeometry();
	}

	return setRes;
}

TaskResult BoardGeometryModel::setParameters(const std::vector<DTO>& params)
{
	paramsBatchUpdating_ = true;

	TaskResult setRes = ParameterOwner::setParameters(params);

	paramsBatchUpdating_ = false;

	if (setRes.isSuccess())
	{
		patternTypeChanged();
		buildBoardGeometry();
	}

	return setRes;
}

TaskResult BoardGeometryModel::resetParameter(
    const std::string& paramId,
    const std::string& categoryId)
{
	TaskResult resetRes = ParameterOwner::resetParameter(paramId, categoryId);

	if (resetRes.isSuccess() && !paramsBatchUpdating_)
	{
		if (paramId == "pattern_type")
		{
			patternTypeChanged();
		}

		buildBoardGeometry();
	}

	return resetRes;
}

TaskResult BoardGeometryModel::resetDirtyParameters()
{
	paramsBatchUpdating_ = true;

	TaskResult resetRes = ParameterOwner::resetDirtyParameters();

	paramsBatchUpdating_ = false;

	if (resetRes.isSuccess())
	{
		patternTypeChanged();
		buildBoardGeometry();
	}

	return resetRes;
}

const SharedObject<BoardGeometryConfiguration>& BoardGeometryModel::boardGeometry() const
{
	return boardGeometry_;
}

std::vector<std::shared_ptr<ParameterInfo>> BoardGeometryModel::getPatternParameters() const
{
	return getFilteredParams(PatternParametersRegistry::CATEGORY());
}

std::vector<std::shared_ptr<ParameterInfo>> BoardGeometryModel::getBoardGeometryParameters() const
{
	const BoardPattern pattern = UtilityFunctions::enumFromString<BoardPattern>(
		getParameter("pattern_type", PatternParametersRegistry::CATEGORY(), true)->getValue<std::string>()
	).value();

	std::vector<std::shared_ptr<ParameterInfo>> params;

	switch (pattern)
	{
		case BoardPattern::CHESSBOARD:
			params = getFilteredParams(ChessboardParametersRegistry::CATEGORY_GEOMETRY);

			break;

		case BoardPattern::SYMMETRIC_CIRCLES:
		case BoardPattern::ASYMMETRIC_CIRCLES:
			params = getFilteredParams(CircleboardParametersRegistry::CATEGORY_GEOMETRY);

			break;

		case BoardPattern::ARUCO:
			params = getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY());
			UtilityFunctions::moveInto(getFilteredParams(ArucoParametersRegistry::CATEGORY_GEOMETRY()), params);
			break;

		case BoardPattern::CHARUCO:
			params = getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY());
			UtilityFunctions::moveInto(getFilteredParams(ArucoParametersRegistry::CATEGORY_GEOMETRY()), params);
			UtilityFunctions::moveInto(getFilteredParams(CharucoParametersRegistry::CATEGORY_GEOMETRY), params);

			break;

		case BoardPattern::APRIL_TAG:
			params = getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY());
			UtilityFunctions::moveInto(getFilteredParams(AprilTagParametersRegistry::CATEGORY_GEOMETRY), params);

			break;

		default:
			break;
	}

	return params;
}

///////////////////////////////////////////////////////////////////////////////////////

void BoardGeometryModel::init()
{
	std::vector<std::shared_ptr<ParameterInfo>> infoVec;

	{
		PatternParametersRegistry baseDetParamsRegistry;
		UtilityFunctions::moveInto(baseDetParamsRegistry.getAllParameters(), infoVec);
	}

	{
		ChessboardParametersRegistry chessboardParamsRegistry;
		UtilityFunctions::moveInto(
			chessboardParamsRegistry.getMap().getFilteredParams(ChessboardParametersRegistry::CATEGORY_GEOMETRY),
			infoVec
		);
	}

	{
		CircleboardParametersRegistry circleBoardParamsRegistry;
		UtilityFunctions::moveInto(
			circleBoardParamsRegistry.getMap().getFilteredParams(CircleboardParametersRegistry::CATEGORY_GEOMETRY),
			infoVec
		);
	}

	{
		ArucoFamilyParametersRegistry arucoBoardParamsRegistry;
		UtilityFunctions::moveInto(
			arucoBoardParamsRegistry.getMap().getFilteredParams(ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY()),
			infoVec
		);
	}

	{
		ArucoParametersRegistry arucoBoardParamsRegistry;
		UtilityFunctions::moveInto(
			arucoBoardParamsRegistry.getMap().getFilteredParams(ArucoParametersRegistry::CATEGORY_GEOMETRY()),
			infoVec
		);
	}

	{
		CharucoParametersRegistry charucoBoardParamsRegistry;
		UtilityFunctions::moveInto(
			charucoBoardParamsRegistry.getMap().getFilteredParams(CharucoParametersRegistry::CATEGORY_GEOMETRY),
			infoVec
		);
	}

	{
		AprilTagParametersRegistry aprilTagParamsRegistry;
		UtilityFunctions::moveInto(
			aprilTagParamsRegistry.getMap().getFilteredParams(AprilTagParametersRegistry::CATEGORY_GEOMETRY),
			infoVec
		);
	}

	initParameters(infoVec);
}

void BoardGeometryModel::buildBoardGeometry()
{
	std::optional<std::shared_ptr<PatternParameters::Geometry>> geometry;

	try
	{
		const BoardPattern pattern = UtilityFunctions::enumFromString<BoardPattern>(
			getParameter("pattern_type", PatternParametersRegistry::CATEGORY(), true)->getValue<std::string>()
		).value();
		const int patternCols = getParameter("pattern_cols", PatternParametersRegistry::CATEGORY(), true)->getValue<int>();
		const int patternRows = getParameter("pattern_rows", PatternParametersRegistry::CATEGORY(), true)->getValue<int>();

		switch (pattern)
		{
			case BoardPattern::CHESSBOARD:
			{
				geometry = std::make_shared<ChessboardParameters::Geometry>(
					patternCols,
					patternRows,
					static_cast<float>(getParameter("square_size", ChessboardParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<double>())
				);

				break;
			}

			case BoardPattern::SYMMETRIC_CIRCLES:
			case BoardPattern::ASYMMETRIC_CIRCLES:
			{
				geometry = std::make_shared<CircleboardParameters::Geometry>(
					patternCols,
					patternRows,
					static_cast<float>(getParameter("mark_diameter", CircleboardParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<double>()),
					static_cast<float>(getParameter("center_distance", CircleboardParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<double>())
				);

				break;
			}

			case BoardPattern::ARUCO:
			{
				geometry = std::make_shared<ArucoParameters::Geometry>(
					static_cast<float>(getParameter("marker_length", ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY(), true)->getValue<double>()),
					cv::aruco::getPredefinedDictionary(getParameter("dictionary", ArucoParametersRegistry::CATEGORY_GEOMETRY(), true)->getValue<int>())
				);

				break;
			}

			case BoardPattern::CHARUCO:
			{
				geometry = std::make_shared<CharucoParameters::Geometry>(cv::aruco::CharucoBoard{
					cv::Size(patternCols, patternRows),
					static_cast<float>(getParameter("square_size", CharucoParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<double>()),
					static_cast<float>(getParameter("marker_length", ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY(), true)->getValue<double>()),
					cv::aruco::getPredefinedDictionary(getParameter("dictionary", ArucoParametersRegistry::CATEGORY_GEOMETRY(), true)->getValue<int>())
					});

				break;
			}

			case BoardPattern::APRIL_TAG:
			{
				const cv::aruco::PredefinedDictionaryType dict = static_cast<cv::aruco::PredefinedDictionaryType>(getParameter("dictionary", AprilTagParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<int>());

				geometry = std::make_shared<AprilTagParameters::Geometry>(cv::aruco::GridBoard{
					cv::Size(patternCols, patternRows),
					static_cast<float>(getParameter("marker_length", ArucoFamilyParametersRegistry::CATEGORY_GEOMETRY(), true)->getValue<double>()),
					static_cast<float>(getParameter("marker_separation", AprilTagParametersRegistry::CATEGORY_GEOMETRY, true)->getValue<double>()),
					cv::aruco::getPredefinedDictionary(dict)
					}
				);

				break;
			}

			default:
				break;
		}

		if (geometry.has_value())
		{
			boardGeometry_.set({ pattern, std::move(geometry.value()) });
		}
	}
	catch (const std::exception& ex)
	{
		// ...
		auto err = ex.what();
		bool b = true;
	}
}

void BoardGeometryModel::patternTypeChanged()
{
	const BoardPattern pattern = UtilityFunctions::enumFromString<BoardPattern>(
		getParameter("pattern_type", PatternParametersRegistry::CATEGORY(), true)
		->getValue<std::string>()
	).value();

	std::shared_ptr<Parameter> patternColsParam = getCurrentWritableParam(
		"pattern_cols",
		PatternParametersRegistry::CATEGORY()
	);

	std::shared_ptr<Parameter> patternRowsParam = getCurrentWritableParam(
		"pattern_rows",
		PatternParametersRegistry::CATEGORY()
	);

	if (pattern == BoardPattern::ARUCO)
	{
		// Only save the values when entering ARUCO.
		if (!preArucoSize_)
		{
			preArucoSize_ = cv::Size(
				patternColsParam->getValue<int>(),
				patternRowsParam->getValue<int>()
			);
		}

		patternColsParam->resetImposedAccessMode();
		patternColsParam->setValue<int>(1);
		patternColsParam->setImposedAccessMode(
			AccessMode::READONLY,
			"Pattern size is locked at 1x1 when type is ArUco"
		);

		patternRowsParam->resetImposedAccessMode();
		patternRowsParam->setValue<int>(1);
		patternRowsParam->setImposedAccessMode(
			AccessMode::READONLY,
			"Pattern size is locked at 1x1 when type is ArUco"
		);
	}
	else
	{
		// Restore the values from before entering ARUCO.
		if (preArucoSize_)
		{
			patternColsParam->resetImposedAccessMode();
			patternColsParam->setValue<int>(preArucoSize_->width);

			patternRowsParam->resetImposedAccessMode();
			patternRowsParam->setValue<int>(preArucoSize_->height);

			// We are no longer in ARUCO, so the saved values are no longer needed.
			preArucoSize_.reset();
		}
		else
		{
			// Not previously in ARUCO: just make sure they're writable.
			patternColsParam->resetImposedAccessMode();
			patternRowsParam->resetImposedAccessMode();
		}
	}

	//publish(MessageBody(MSG_PATTERN_TYPE_CHANGED));
}

std::shared_ptr<const ParameterOwner> BoardGeometryModel::getSharedParameterOwner() const
{
	return std::static_pointer_cast<const ParameterOwner>(shared_from_this());
}