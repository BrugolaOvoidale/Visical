#include "CameraIntrinsicsBuilder.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/CameraIntrinsicsRegistry.hpp>
#include <calibration/DistortionModelRegistry.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include "CameraIntrinsicsModelMessages.hpp"


CameraIntrinsicsBuilder::CameraIntrinsicsBuilder()
{
	init();
}

///////////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<CameraIntrinsicsBuilder> CameraIntrinsicsBuilder::create()
{
	struct Enabler : CameraIntrinsicsBuilder
	{
		Enabler(): CameraIntrinsicsBuilder()
		{
		}
	};

	return std::make_shared<Enabler>();
}

TaskResult CameraIntrinsicsBuilder::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    const std::string& value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildCamIntrinsics();
	}

    return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    int value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    double value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameter(
	const std::string& paramId,
	const std::string& categoryId,
	const std::variant<std::monostate, std::string, int, double, bool>& value)
{
	TaskResult setRes = ParameterOwner::setParameter(paramId, categoryId, value);

	if (setRes.isSuccess() && !paramsBatchUpdating_)
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameters(const std::vector<DTO>& params)
{
	paramsBatchUpdating_ = true;

	TaskResult setRes = ParameterOwner::setParameters(params);

	paramsBatchUpdating_ = false;

	if (setRes.isSuccess())
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::setParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params)
{
	paramsBatchUpdating_ = true;

	TaskResult setRes = ParameterOwner::setParameters(params);

	paramsBatchUpdating_ = false;

	if (setRes.isSuccess())
	{
		buildCamIntrinsics();
	}

	return setRes;
}

TaskResult CameraIntrinsicsBuilder::resetParameter(
    const std::string& paramId,
    const std::string& categoryId)
{
	TaskResult resetRes = ParameterOwner::resetParameter(paramId, categoryId);

	if (resetRes.isSuccess())
	{
		buildCamIntrinsics();
	}

	return resetRes;
}

TaskResult CameraIntrinsicsBuilder::resetDirtyParameters()
{
	paramsBatchUpdating_ = true;

	TaskResult resetRes = ParameterOwner::resetDirtyParameters();

	paramsBatchUpdating_ = false;

	if (resetRes.isSuccess())
	{
		buildCamIntrinsics();
	}

	return resetRes;
}

TaskResult CameraIntrinsicsBuilder::automaticMode()
{
	try
	{
		CameraIntrinsics camIntrinsics = CameraIntrinsics::automatic(
			getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			UtilityFunctions::enumFromString<DistortionModel::Type>(
				getParameter("distortion_type", DistortionModelRegistry::CATEGORY)->getValue<std::string>()).value()
		);

		cameraIntrinsics_ = std::make_unique<CameraIntrinsics>(std::move(camIntrinsics));

		publish(MessageBodyP<CameraIntrinsics>(MSG_BUILT_CAMERA_INTRINSICS, *cameraIntrinsics_));
	}
	catch (const std::exception& ex)
	{
		return { false, { ex.what(), Log::Level::ERR } };
	}

	return true;
}

TaskResult CameraIntrinsicsBuilder::fromHardwareMode()
{
	try
	{
		CameraIntrinsics camIntrinsics = CameraIntrinsics::fromHardware(
			getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			getParameter("focal_length", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			getParameter("pixel_pitch_width", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			getParameter("pixel_pitch_height", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			UtilityFunctions::enumFromString<DistortionModel::Type>(
				getParameter("distortion_type", DistortionModelRegistry::CATEGORY)->getValue<std::string>()).value()
		);

		cameraIntrinsics_ = std::make_unique<CameraIntrinsics>(std::move(camIntrinsics));

		publish(MessageBodyP<CameraIntrinsics>(MSG_BUILT_CAMERA_INTRINSICS, *cameraIntrinsics_));
	}
	catch (const std::exception& ex)
	{
		return { false, { ex.what(), Log::Level::ERR } };
	}
	
	return true;
}

TaskResult CameraIntrinsicsBuilder::freeMode()
{
	try
	{
		const DistortionModel::Type distType = UtilityFunctions::enumFromString<DistortionModel::Type>(
			getParameter("distortion_type", DistortionModelRegistry::CATEGORY, true)->getValue<std::string>()
		).value();
	
		std::optional<DistortionModel> distModel;

		switch (distType)
		{
			case DistortionModel::Type::STANDARD:
				distModel = DistortionModel::standard(
					getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>()
				);

				break;

			case DistortionModel::Type::RATIONAL:
				distModel = DistortionModel::rational(
					getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>()
				);

				break;

			case DistortionModel::Type::THIN_PRISM:
				distModel = DistortionModel::thinPrism(
					getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("s1", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s2", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s3", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s4", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>()
				);

				break;

			case DistortionModel::Type::TILTED:
				distModel = DistortionModel::tilted(
					getParameter("k1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p1", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("p2", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k3", DistortionModelRegistry::CATEGORY_STANDARD, true)->getValue<double>(),
					getParameter("k4", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k5", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("k6", DistortionModelRegistry::CATEGORY_RATIONAL, true)->getValue<double>(),
					getParameter("s1", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s2", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s3", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("s4", DistortionModelRegistry::CATEGORY_THIN_PRISM, true)->getValue<double>(),
					getParameter("tx", DistortionModelRegistry::CATEGORY_TILTED, true)->getValue<double>(),
					getParameter("ty", DistortionModelRegistry::CATEGORY_TILTED, true)->getValue<double>()
				);

				break;
		}

		CameraIntrinsics camIntrinsics = CameraIntrinsics::free(
			getParameter("image_width", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			getParameter("image_height", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<int>(),
			getParameter("fx", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			getParameter("fy", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			getParameter("cx", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			getParameter("cy", CameraIntrinsicsRegistry::CATEGORY, true)->getValue<double>(),
			distModel.value()
		);

		cameraIntrinsics_ = std::make_unique<CameraIntrinsics>(std::move(camIntrinsics));

		publish(MessageBodyP<CameraIntrinsics>(MSG_BUILT_CAMERA_INTRINSICS, *cameraIntrinsics_));
	}
	catch (const std::exception& ex)
	{
		return { false, { ex.what(), Log::Level::ERR } };
	}

	return true;
}

CameraIntrinsics CameraIntrinsicsBuilder::getCameraIntrinsics() const
{
	return *cameraIntrinsics_;
}

///////////////////////////////////////////////////////////////////////////////////////

void CameraIntrinsicsBuilder::init()
{
	std::vector<std::shared_ptr<ParameterInfo>> infoVec;

	{
		CameraIntrinsicsRegistry camIntrinsicsRegistry;
		UtilityFunctions::moveInto(camIntrinsicsRegistry.getAllParameters(), infoVec);
	}

	{
		DistortionModelRegistry distModelRegistry;
		UtilityFunctions::moveInto(distModelRegistry.getAllParameters(), infoVec);
	}

	initParameters(infoVec);

	automaticMode();
}

void CameraIntrinsicsBuilder::buildCamIntrinsics()
{
	TaskResult res;

	switch (cameraIntrinsics_->mode())
	{
		case CameraIntrinsics::Mode::AUTOMATIC:
			res = automaticMode();

			break;

		case CameraIntrinsics::Mode::FROM_HARDWARE:
			res = fromHardwareMode();

			break;

		case CameraIntrinsics::Mode::FREE:
			res = freeMode();

			break;
	}
}

std::shared_ptr<const ParameterOwner> CameraIntrinsicsBuilder::getSharedParameterOwner() const
{
	return std::static_pointer_cast<const ParameterOwner>(shared_from_this());
}