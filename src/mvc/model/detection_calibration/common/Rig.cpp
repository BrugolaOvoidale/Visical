#include "Rig.hpp"
#include <stdexcept>


Rig::Rig(
    std::string refCamId,
    std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics,
    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras)
{
    if (!camerasIntrinsics.contains(refCamId))
    {
        throw std::invalid_argument("Reference camera Id must be in the list of camera Ids.");
    }

    for (const auto& [camId, _] : calibratedCameras)
    {
        if (!camerasIntrinsics.contains(camId))
        {
            throw std::invalid_argument("All camera Ids inside calibratedCameras must be in the list of camera Ids.");
        }
    }

    refCamId_ = std::move(refCamId);

    camerasIntrinsics_ = std::move(camerasIntrinsics);

    calibratedCameras_ = std::move(calibratedCameras);

    type_ = camerasIntrinsics_.size() > 1 ? Type::MULTI : Type::MONOCULAR;
}

/////////////////////////////////////

Rig Rig::monocular(
    std::string cameraId,
    CameraIntrinsics cameraIntrinsics,
    std::optional<EvaluatedCalibratedCamera> calibratedCamera)
{
    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras;
    if (calibratedCamera.has_value())
        calibratedCameras.emplace(cameraId, std::move(calibratedCamera.value()));

    return Rig(
        cameraId,
        std::unordered_map<std::string, CameraIntrinsics>{ {cameraId, std::move(cameraIntrinsics)}},
        std::move(calibratedCameras)
    );
}

Rig Rig::multi(
    std::string refCamId,
    std::unordered_map<std::string, CameraIntrinsics> camerasIntrinsics,
    std::unordered_map<std::string, EvaluatedCalibratedCamera> calibratedCameras)
{
    return Rig(
        std::move(refCamId),
        std::move(camerasIntrinsics),
        std::move(calibratedCameras)
    );
}

/////////////////////////////////////

const std::string& Rig::referenceCameraId() const
{
    return refCamId_;
}

std::vector<std::string> Rig::camerasIds() const
{
    std::vector<std::string> camerasIds;
    camerasIds.reserve(camerasIntrinsics_.size());

    for (const auto& [camId, _] : camerasIntrinsics_) camerasIds.push_back(camId);

    return camerasIds;
}

const std::unordered_map<std::string, CameraIntrinsics>& Rig::camerasIntrinsics() const
{
    return camerasIntrinsics_;
}

const std::unordered_map<std::string, EvaluatedCalibratedCamera>& Rig::calibratedCameras() const
{
    return calibratedCameras_;
}

Rig::Type Rig::type() const
{
    return type_;
}