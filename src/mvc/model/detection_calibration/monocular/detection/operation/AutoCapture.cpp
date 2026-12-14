#include "AutoCapture.hpp"
#include <algorithm>
#include "board_sequence/plugins/ImagesCountCheck/ImagesCountCheck.hpp"


/**
 * @brief Pure decision rule: does adding a board make the sequence evaluation
 * meaningfully better?
 */
static bool accepts(
    const std::shared_ptr<EvaluatedBoardSequence>& previous,
    const std::shared_ptr<EvaluatedBoardSequence>& candidate)
{
    constexpr double MIN_PROGRESS = 0.1;

    const std::vector<std::shared_ptr<PluginResult>>& oldAssessments = previous->assessments();

    auto previousOf = [&](const std::shared_ptr<PluginResult>& result) -> std::shared_ptr<PluginResult>
    {
        const auto found = std::find_if(
            oldAssessments.begin(), oldAssessments.end(),
            [&](const auto& c) { return c->plugin()->id() == result->plugin()->id(); }
        );

        return found != oldAssessments.end() ? *found : nullptr;
    };

    bool onlyImageCountChanged = true;
    bool hasRealProgress = false;
    bool imagesGotBetter = false;

    for (const auto& result : candidate->assessments())
    {
        const auto before = previousOf(result);
        if (!before)
            continue;

        const bool wasNotOk = before->severity() != EvaluationSeverity::OK;
        const bool isNotOk = result->severity() != EvaluationSeverity::OK;

        if (result->plugin()->id() == ImagesCountCheck::ID)
        {
            if (wasNotOk)
                imagesGotBetter = result->score() > before->score();

            continue;
        }

        if (isNotOk)
            onlyImageCountChanged = false;

        if (wasNotOk && result->score() - before->score() > MIN_PROGRESS)
            hasRealProgress = true;
    }

    return hasRealProgress || (onlyImageCountChanged && imagesGotBetter);
}

///////////////////////////////////////////////////////////////////////////////


AutoCaptureService::AutoCaptureService(
    const std::shared_ptr<DetectionRepository>& repository,
    const std::shared_ptr<SequenceEvaluationService>& sequence)
    : repository_(repository),
    sequence_(sequence)
{
}

AutoCaptureService::~AutoCaptureService() = default;

///////////////////////////////////////////////////////////////////////////////

void AutoCaptureService::setEnabled(bool enabled)
{
    enabled_.store(enabled);
}

bool AutoCaptureService::enabled() const
{
    return enabled_.load();
}

bool AutoCaptureService::tryCapture(
    const std::shared_ptr<EvaluatedBoard>& evalBoard,
    const std::shared_ptr<const CvImage>& original)
{
    if (evalBoard->status() != EvaluatedBoard::Status::GOOD)
        return false;

    const std::shared_ptr<EvaluatedBoardSequence> previous = sequence_->latest();
    if (previous && previous->status() == EvaluatedBoardSequence::Status::GOOD)
        return false;   // Nothing left to gain

    const std::shared_ptr<EvaluatedBoardSequence> candidate = sequence_->evaluateWithCandidate(evalBoard->object());

    if (previous && !accepts(previous, candidate))
        return false;

    repository_->insert(std::make_shared<DetectionResultSnap>(evalBoard), original);
    sequence_->store(candidate);

    return true;
}
