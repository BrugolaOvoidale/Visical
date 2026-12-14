#include "SetupModel.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>
#include <calibration/CameraIntrinsicsRegistry.hpp>
#include <calibration/DistortionModelRegistry.hpp>
#include "CameraIntrinsicsBuilder.hpp"
#include "CameraIntrinsicsModelMessages.hpp"
#include "SetupModelMessages.hpp"


SetupModel::SetupModel(const SharedObject<Rig>& rig)
	: rig_(rig)
{
	init();
}

///////////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<SetupModel> SetupModel::create(const SharedObject<Rig>& rig)
{
	struct Enabler : SetupModel
	{
		Enabler(const SharedObject<Rig>& rig)
			: SetupModel(rig)
		{
		}
	};

	return std::make_shared<Enabler>(rig);
}

void SetupModel::setRig(
	const std::string& referenceCameraId,
	const std::vector<std::string>& camerasIds)
{
	if (std::find(camerasIds.begin(), camerasIds.end(), referenceCameraId) == camerasIds.end())
	{
		throw std::invalid_argument("camerasIds must contain referenceCameraId");
	}

	std::unique_lock lock(mutex_);

	const Rig oldRig = rig_.get();
	std::unordered_map<std::string, CameraIntrinsics> camIntrinsics = oldRig.camerasIntrinsics();
	std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras = oldRig.calibratedCameras();

	for (const auto& camId : camerasIds)
	{
		// It is new, add
		if (!models_.contains(camId))
		{
			std::shared_ptr<CameraIntrinsicsBuilder> newModel = CameraIntrinsicsBuilder::create();

			newModel->setParameters(getDefaultFilteredParams());

			newModel->saveParameters();

			newModel->subscribe(MSG_BUILT_CAMERA_INTRINSICS, &SetupModel::onBuiltCameraIntrinsics, this);

			models_.emplace(
				camId,
				newModel
			);

			camIntrinsics.emplace(
				camId,
				newModel->getCameraIntrinsics()
			);
		}
	}

	for (auto it = models_.begin(); it != models_.end(); )
	{
		const auto& camId = it->first;
		const bool found = std::find(camerasIds.begin(), camerasIds.end(), camId) != camerasIds.end();

		if (!found)
		{
			camIntrinsics.erase(camId);
			calibratedCameras.erase(camId);
			it = models_.erase(it);   // erase returns iterator to the next element
		}
		else
		{
			++it;
		}
	}

	rig_.set({
		referenceCameraId,
		std::move(camIntrinsics),
		std::move(calibratedCameras),
	});
}

const SharedObject<Rig>& SetupModel::getRig() const
{
	return rig_;
}

void SetupModel::setCameraIntrinsicsMode(CameraIntrinsics::Mode mode)
{
	cameraIntrinsicsMode_ = mode;
}

CameraIntrinsics::Mode SetupModel::getCameraIntrinsicsMode() const
{
	return cameraIntrinsicsMode_;
}

std::shared_ptr<CameraIntrinsicsBuilder> SetupModel::getBuilder(const std::string& cameraId)
{
	if (!models_.contains(cameraId))
		return nullptr;

	return models_.at(cameraId);
}

std::vector<std::shared_ptr<CameraIntrinsicsBuilder>> SetupModel::getAllBuilders()
{
	std::unique_lock lock(mutex_);

	std::vector<std::shared_ptr<CameraIntrinsicsBuilder>> builders;
	builders.reserve(models_.size());

	for (const auto& [_, m] : models_) builders.push_back(m);

	return builders;
}

///////////////////////////////////////////////////////////////////////////////////////

void SetupModel::init()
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

	{
		const std::vector<std::string>& camerasIds = rig_.get().camerasIds();

		for (const auto& camId : camerasIds)
		{
			std::shared_ptr<CameraIntrinsicsBuilder> newModel = CameraIntrinsicsBuilder::create();

			newModel->setParameters(getDefaultFilteredParams());

			newModel->saveParameters();

			newModel->subscribe(MSG_BUILT_CAMERA_INTRINSICS, &SetupModel::onBuiltCameraIntrinsics, this);

			models_.emplace(
				camId,
				std::move(newModel)
			);
		}
	}
}

std::shared_ptr<const ParameterOwner> SetupModel::getSharedParameterOwner() const
{
	return std::static_pointer_cast<const ParameterOwner>(shared_from_this());
}

//
void SetupModel::builtCameraIntrinsics(const MessageP<CameraIntrinsics>& message)
{
	const SourceId sourceId = message.sourceId();
	const CameraIntrinsics& cameraIntrinsics = message.body().getPayload();

	std::unique_lock lock(mutex_);

	for (const auto& [camId, model] : models_)
	{
		if (model->id() == sourceId)
		{
			const Rig oldRig = rig_.get();
			std::unordered_map<std::string, CameraIntrinsics> newCamIntrinsics = oldRig.camerasIntrinsics();
			std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras = oldRig.calibratedCameras();
			
			newCamIntrinsics.at(camId) = cameraIntrinsics;
			calibratedCameras.erase(camId);

			rig_.set({
				oldRig.referenceCameraId(),
				std::move(newCamIntrinsics),
				std::move(calibratedCameras)
			});

			break;
		}
	}
}

void SetupModel::onBuiltCameraIntrinsics(const MessageP<CameraIntrinsics>& message)
{
	builtCameraIntrinsics(message);
}
