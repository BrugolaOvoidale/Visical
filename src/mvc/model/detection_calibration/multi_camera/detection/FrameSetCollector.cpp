#include "FrameSetCollector.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionResult.hpp>


FrameSetCollector::~FrameSetCollector() = default;

//////////////////////////////////////////////////

void FrameSetCollector::reset(const std::vector<std::string>& cameraIds)
{
    slots_.clear();
    slots_.reserve(cameraIds.size());

    for (const auto& id : cameraIds)
        slots_.emplace(id, std::nullopt);
}

void FrameSetCollector::clear()
{
    for (auto& [_, slot] : slots_)
        slot.reset();
}

bool FrameSetCollector::fill(const std::string& cameraId, std::shared_ptr<DetectionResult> result)
{
    auto it = slots_.find(cameraId);
    if (it == slots_.end())
        return false;

    it->second = std::move(result);

    return true;
}

bool FrameSetCollector::fillIfEmpty(const std::string& cameraId, std::shared_ptr<DetectionResult> result)
{
    auto it = slots_.find(cameraId);
    if (it == slots_.end() || it->second.has_value())
        return false;

    it->second = std::move(result);
    return true;
}

bool FrameSetCollector::allFilled() const
{
    if (slots_.empty())
        return false;

    for (const auto& [_, slot] : slots_)
    {
        if (!slot.has_value())
            return false;
    }

    return true;
}

bool FrameSetCollector::anyFilled() const
{
    for (const auto& [_, slot] : slots_)
    {
        if (slot.has_value())
            return true;
    }

    return false;
}

std::unordered_map<std::string, std::shared_ptr<DetectionResult>> FrameSetCollector::drain()
{
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results;
    results.reserve(slots_.size());

    for (auto& [cameraId, slot] : slots_)
    {
        if (slot.has_value() && slot.value())
            results.emplace(cameraId, slot.value());

        slot.reset();
    }

    return results;
}
