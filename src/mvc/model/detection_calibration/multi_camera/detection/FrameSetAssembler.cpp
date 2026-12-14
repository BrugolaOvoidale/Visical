#include "FrameSetAssembler.hpp"
#include "DetectorPool.hpp"


FrameSetAssembler::FrameSetAssembler(
    std::shared_ptr<FrameSetEvaluator> evaluator,
    std::shared_ptr<DetectorPool> pool)
    : evaluator_(std::move(evaluator)),
    detectorPool_(std::move(pool))
{

}

FrameSetAssembler::~FrameSetAssembler() = default;

//////////////////////////////////////////////////////////////////////////////////

std::shared_ptr<EvaluatedFrameSet> FrameSetAssembler::evaluate(const std::shared_ptr<DetectionFrameSetResult>& result) const
{
    return std::make_shared<EvaluatedFrameSet>(std::move(evaluator_->evaluate(result)));
}

std::shared_ptr<EvaluatedFrameSet> FrameSetAssembler::withCamera(
    const std::shared_ptr<EvaluatedFrameSet>& base,
    const std::string& cameraId,
    const std::shared_ptr<DetectionResult>& result) const
{
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results = base->object()->frameSet();
    results.insert_or_assign(cameraId, result);

    return evaluate(
        std::make_shared<DetectionFrameSetResult>(base->object()->frameSetMetadata(), std::move(results), base->object()->source())
    );
}

std::shared_ptr<EvaluatedFrameSet> FrameSetAssembler::withoutCamera(
    const std::shared_ptr<EvaluatedFrameSet>& base,
    const std::string& cameraId) const
{
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> results = base->object()->frameSet();
    results.erase(cameraId);

    if (results.empty())
        return nullptr;

    return evaluate(
        std::make_shared<DetectionFrameSetResult>(base->object()->frameSetMetadata(), std::move(results), base->object()->source())
    );
}

std::shared_ptr<EvaluatedFrameSet> FrameSetAssembler::reEvaluate(const std::shared_ptr<EvaluatedFrameSet>& set) const
{
    return std::make_shared<EvaluatedFrameSet>(std::move(evaluator_->evaluate(set->object())));
}

std::shared_ptr<EvaluatedFrameSet> FrameSetAssembler::reEvaluate(
    const std::shared_ptr<EvaluatedFrameSet>& set,
    const std::string& pluginId) const
{
    return std::make_shared<EvaluatedFrameSet>(evaluator_->updateEvaluation(set->object(), pluginId));
}
