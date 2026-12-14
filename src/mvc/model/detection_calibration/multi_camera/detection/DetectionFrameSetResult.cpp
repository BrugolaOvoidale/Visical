#include "DetectionFrameSetResult.hpp"
#include <calibration/Board.hpp>


DetectionFrameSetResult::DetectionFrameSetResult(
    const std::shared_ptr<FrameSetMetadata>& meta,
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results,
    DetectionResult::Source source)
	: results_(std::move(results)),
    frameSetMeta_(std::move(meta)),
    source_(std::move(source)),
    timestamp_(std::chrono::steady_clock::now())
{
}

/////////////////////////////////////////////////////

const std::shared_ptr<FrameSetMetadata>& DetectionFrameSetResult::frameSetMetadata() const
{
    return frameSetMeta_;
}

DetectionResult::Source DetectionFrameSetResult::source() const
{
    return source_;
}

const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& DetectionFrameSetResult::frameSet() const
{
    return results_;
}

bool DetectionFrameSetResult::isDetected() const
{
    for (const auto& [_, detRes] : results_)
    {
        if (detRes->evaluatedBoard()->object()->isDetected())
            return true;
    }

    return false;
}

const std::chrono::steady_clock::time_point& DetectionFrameSetResult::timestamp() const
{
    return timestamp_;
}