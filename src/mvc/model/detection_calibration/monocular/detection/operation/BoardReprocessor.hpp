#pragma once
#include <coalescing_runner/CoalescingRunner.hpp>
#include <message_logger/MessageLogSink.hpp>
#include "DetectionPipeline.hpp"
#include "DetectionRepository.hpp"
#include "DetectionSession.hpp"
#include "SequenceEvaluationService.hpp"

/**
 * @brief Re-detects / re-evaluates every stored board.
 *
 * Requests that arrive while a pass is running are coalesced: the running
 * loop simply performs one more pass when it finishes.
 */
class BoardReprocessor : public CoalescingRunner, public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using BoardEvaluator = Evaluator<std::shared_ptr<Board>>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    BoardReprocessor(
        const std::shared_ptr<DetectionSession>& session,
        const std::shared_ptr<DetectionRepository>& repository,
        const std::shared_ptr<SequenceEvaluationService>& sequence,
        const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
        std::shared_ptr<BoardEvaluator> boardEvaluator,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~BoardReprocessor();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Full re-detection from the original images. */
    TaskResult redetectAll();

    /** @brief Re-evaluation of the stored boards (all checks). */
    TaskResult reevaluateAll();

    /** @brief Re-evaluation of the stored boards, one check only. */
    TaskResult reevaluateAll(const std::string& pluginId);

private:
    using EvaluateFn = std::function<EvaluatedBoard(const std::shared_ptr<DetectionResult>&)>;

    TaskResult reevaluate(const EvaluateFn& evaluate);

private:
    std::shared_ptr<DetectionSession> session_;

    std::shared_ptr<DetectionRepository> repository_;

    std::shared_ptr<SequenceEvaluationService> sequence_;

    std::shared_ptr<const DetectionPipelineFactory> pipelines_;

    std::shared_ptr<BoardEvaluator> boardEvaluator_;
};
