#include "SequenceEvaluationService.hpp"

SequenceEvaluationService::SequenceEvaluationService(
    std::shared_ptr<SequenceEvaluator> evaluator,
    const std::shared_ptr<DetectionRepository>& repository,
    const std::shared_ptr<IDetectionEvents>& events)
    : evaluator_(std::move(evaluator)),
    repository_(repository),
    events_(events)
{
}

SequenceEvaluationService::~SequenceEvaluationService() = default;

//////////////////////////////////////////////////////////////////

std::shared_ptr<EvaluatedBoardSequence> SequenceEvaluationService::latest() const
{
    std::shared_lock lock(mutex_);
    return latest_;
}

void SequenceEvaluationService::invalidate()
{
    invalid_.store(true);
}

std::shared_ptr<EvaluatedBoardSequence> SequenceEvaluationService::reEvaluateAll()
{
    std::shared_ptr<EvaluatedBoardSequence> evaluation = evaluateRepository();

    store(evaluation);

    return evaluation;
}

std::shared_ptr<EvaluatedBoardSequence> SequenceEvaluationService::reEvaluate(const std::string& pluginId)
{
    std::shared_ptr<EvaluatedBoardSequence> evaluation;

    // If the board set changed, the previous evaluation cannot be patched.
    const bool wasInvalid = invalid_.exchange(false);
    const std::shared_ptr<EvaluatedBoardSequence> previous = latest();

    if (!wasInvalid && previous)
        evaluation = std::make_shared<EvaluatedBoardSequence>(evaluator_->updateEvaluation(*previous, pluginId));
    else
        evaluation = evaluateRepository();

    store(evaluation);
    return evaluation;
}

std::shared_ptr<EvaluatedBoardSequence> SequenceEvaluationService::evaluateWithCandidate(
    const std::shared_ptr<Board>& candidate) const
{
    const std::vector<std::shared_ptr<EvaluatedBoard>> detected = repository_->detectedBoards();

    std::vector<std::shared_ptr<Board>> boards;
    boards.reserve(detected.size() + 1);
    boards.push_back(candidate);

    for (const auto& e : detected)
        boards.push_back(e->object());

    return std::make_shared<EvaluatedBoardSequence>(std::move(evaluator_->evaluate(boards)));
}

void SequenceEvaluationService::store(const std::shared_ptr<EvaluatedBoardSequence>& evaluation)
{
    {
        std::unique_lock lock(mutex_);
        latest_ = evaluation;
    }

    events_->sequenceReevaluated(evaluation);
}

//////////////////////////////////////////////////////////////////

std::shared_ptr<EvaluatedBoardSequence> SequenceEvaluationService::evaluateRepository() const
{
    std::vector<std::shared_ptr<Board>> boards;
    for (const auto& e : repository_->detectedBoards())
        boards.push_back(e->object());

    return std::make_shared<EvaluatedBoardSequence>(std::move(evaluator_->evaluate(boards)));
}