#include "FrameSetSequenceService.hpp"
#include "DetectorPool.hpp"


static std::shared_ptr<EvaluatedFrameSetSequence> toSequence(EvaluationResult<RigSequence> result)
{
    return std::make_shared<EvaluatedFrameSetSequence>(
        std::move(result.object().frameSets),
        result.assessments()
    );
}

static std::unordered_map<std::string, CalibratedCamera> calibratedCameras(const Rig& rig)
{
    const std::unordered_map<std::string, EvaluatedCalibratedCamera> evaluated = rig.calibratedCameras();

    std::unordered_map<std::string, CalibratedCamera> cameras;
    cameras.reserve(evaluated.size());

    for (const auto& [camId, camera] : evaluated) cameras.emplace(camId, camera.object());

    return cameras;
}

/////////////////////////////////////////////////

FrameSetSequenceService::FrameSetSequenceService(
    std::shared_ptr<Evaluator<RigSequence>> evaluator,
    const std::shared_ptr<FrameSetRepository>& repository,
    const std::shared_ptr<DetectorPool>& pool,
    SharedObject<Rig> rig,
    const std::shared_ptr<IMultiCameraEvents>& events,
    TaskPoster post)
    : evaluator_(std::move(evaluator)),
    repository_(repository),
    detectorPool_(pool),
    rig_(std::move(rig)),
    events_(events),
    post_(std::move(post))
{
}

FrameSetSequenceService::~FrameSetSequenceService() = default;

/////////////////////////////////////////////////

std::shared_ptr<EvaluatedFrameSetSequence> FrameSetSequenceService::latest() const
{
    std::shared_lock lock(mutex_);
    return latest_;
}

void FrameSetSequenceService::invalidate()
{
    invalid_.store(true);
}

std::shared_ptr<EvaluatedFrameSetSequence> FrameSetSequenceService::reEvaluateAll()
{
    auto evaluation = evaluateRepository();
    store(evaluation);

    return evaluation;
}

std::shared_ptr<EvaluatedFrameSetSequence> FrameSetSequenceService::reEvaluate(const std::string& pluginId)
{
    std::shared_ptr<EvaluatedFrameSetSequence> evaluation;

    const bool wasInvalid = invalid_.exchange(false);
    const auto previous = latest();

    if (!wasInvalid && previous)
    {
        evaluation = toSequence(evaluator_->updateEvaluation(
            { RigSequence(previous->object(), calibratedCameras(rig_.get())), previous->assessments() },
            pluginId
        ));
    }
    else
    {
        evaluation = evaluateRepository();
    }

    store(evaluation);

    return evaluation;
}

std::shared_ptr<EvaluatedFrameSetSequence> FrameSetSequenceService::evaluateWithCandidate(
    const std::shared_ptr<EvaluatedFrameSet>& candidate) const
{
    std::vector<std::shared_ptr<DetectionFrameSetResult>> frameSets;
    for (const auto& [_, evalSet] : repository_->info().getAll())
        frameSets.push_back(evalSet->object());

    frameSets.push_back(candidate->object());

    return toSequence(evaluator_->evaluate(RigSequence(std::move(frameSets), calibratedCameras(rig_.get()))));
}

void FrameSetSequenceService::store(const std::shared_ptr<EvaluatedFrameSetSequence>& evaluation)
{
    {
        std::unique_lock lock(mutex_);
        latest_ = evaluation;
    }

    events_->sequenceReevaluated(evaluation);
}

void FrameSetSequenceService::scheduleReEvaluateAll()
{
    post_([this] { reEvaluateAll(); });
}

void FrameSetSequenceService::scheduleReEvaluate(const std::string& pluginId)
{
    post_([this, pluginId] { reEvaluate(pluginId); });
}

/////////////////////////////////////////////////

std::shared_ptr<EvaluatedFrameSetSequence> FrameSetSequenceService::evaluateRepository() const
{
    std::vector<std::shared_ptr<DetectionFrameSetResult>> frameSets;
    for (const auto& [_, evalSet] : repository_->info().getAll())
        frameSets.push_back(evalSet->object());

    return toSequence(evaluator_->evaluate(RigSequence(std::move(frameSets), calibratedCameras(rig_.get()))));
}