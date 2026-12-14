#pragma once
#include <atomic>
#include <shared_mutex>
#include <evaluator/Evaluator.hpp>
#include "DetectionRepository.hpp"

/**
 * @brief Evaluates the whole set of detected boards (coverage, image count...)
 * and keeps the latest evaluation.
 */
class SequenceEvaluationService
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using SequenceEvaluator = Evaluator<std::vector<std::shared_ptr<Board>>>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    SequenceEvaluationService(
        std::shared_ptr<SequenceEvaluator> evaluator,
        const std::shared_ptr<DetectionRepository>& repository,
        const std::shared_ptr<IDetectionEvents>& events
    );

    ~SequenceEvaluationService();


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    std::shared_ptr<EvaluatedBoardSequence> latest() const;

    /** @brief The board set changed: the next single-check update must do a full evaluation. */
    void invalidate();

    /** @brief Full evaluation of the repository content; stores and notifies it. */
    std::shared_ptr<EvaluatedBoardSequence> reEvaluateAll();

    /** @brief Re-runs a single plugin on top of the latest evaluation when possible. */
    std::shared_ptr<EvaluatedBoardSequence> reEvaluate(const std::string& pluginId);

    /** @brief Evaluates "repository + candidate" without storing anything. */
    std::shared_ptr<EvaluatedBoardSequence> evaluateWithCandidate(const std::shared_ptr<Board>& candidate) const;

    /** @brief Stores 'evaluation' as the latest one and notifies it. */
    void store(const std::shared_ptr<EvaluatedBoardSequence>& evaluation);

private:
    std::shared_ptr<EvaluatedBoardSequence> evaluateRepository() const;

private:
    std::shared_ptr<SequenceEvaluator> evaluator_;

    std::shared_ptr<DetectionRepository> repository_;

    std::shared_ptr<IDetectionEvents> events_;

    std::atomic<bool> invalid_{ false };

    mutable std::shared_mutex mutex_;
    std::shared_ptr<EvaluatedBoardSequence> latest_;
};
