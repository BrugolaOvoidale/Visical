#include "MultiCameraCalibrationResult.hpp"


MultiCameraCalibrationResult::MultiCameraCalibrationResult(
    EvaluatedCalibratedRig evaluatedRig,
    std::vector<EvaluatedCalibratedFrameSetEntry> evaluatedSets,
    std::unordered_map<std::string, CalibratedCamera> usedCameras,
    std::unordered_map<CameraId, std::string> cameraIdTranslator)
    : evaluatedRig_(std::move(evaluatedRig)),
    evaluatedSets_(evaluatedSets),
    usedCameras_(std::move(usedCameras)),
    cameraIdToString_(std::move(cameraIdTranslator))
{
    stringToCameraId_.reserve(cameraIdToString_.size());
    for (const auto [k, v] : cameraIdToString_) stringToCameraId_.emplace(v, k);
}

////////////////////////////////////////

const EvaluatedCalibratedRig& MultiCameraCalibrationResult::rig() const
{
    return evaluatedRig_;
}

const std::vector<EvaluatedCalibratedFrameSetEntry>& MultiCameraCalibrationResult::evaluatedSets() const
{
    return evaluatedSets_;
}

std::vector<std::string> MultiCameraCalibrationResult::camerasIds() const
{
    std::vector<std::string> ids;
    ids.reserve(usedCameras_.size());

    for (const auto& [id, _] : usedCameras_) ids.push_back(id);

    return ids;
}

const std::unordered_map<std::string, CalibratedCamera>& MultiCameraCalibrationResult::usedCameras() const
{
    return usedCameras_;
}

const std::unordered_map<CameraId, std::string>& MultiCameraCalibrationResult::cameraIdToString() const
{
    return cameraIdToString_;
}

const std::unordered_map<std::string, CameraId>& MultiCameraCalibrationResult::stringToCameraId() const
{
    return stringToCameraId_;
}
