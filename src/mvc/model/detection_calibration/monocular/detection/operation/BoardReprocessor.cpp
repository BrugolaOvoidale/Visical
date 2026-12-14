#include "BoardReprocessor.hpp"


/**
 * @brief Re-wraps an updated evaluated board in the same kind of DetectionResult
 * as 'previous' (this switch used to be pasted three times).
 *
 * A live result that got persisted is stored back as a snapshot, as before.
 */
static std::shared_ptr<DetectionResult> rebuildDetectionResult(
    const std::shared_ptr<DetectionResult>& previous,
    const std::shared_ptr<EvaluatedBoard>& board)
{
    if (previous->source() == DetectionResult::Source::FILE)
    {
        return std::make_shared<DetectionResultFile>(
            board,
            std::static_pointer_cast<DetectionResultFile>(previous)->imagePath());
    }

    return std::make_shared<DetectionResultSnap>(board);
}

//////////////////////////////////

BoardReprocessor::BoardReprocessor(
    const std::shared_ptr<DetectionSession>& session,
    const std::shared_ptr<DetectionRepository>& repository,
    const std::shared_ptr<SequenceEvaluationService>& sequence,
    const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
    std::shared_ptr<BoardEvaluator> boardEvaluator,
    const std::shared_ptr<Logger>& logger)
    : MessageLogSink(logger),
    session_(session),
    repository_(repository),
    sequence_(sequence),
    pipelines_(pipelines),
    boardEvaluator_(std::move(boardEvaluator))
{
}

BoardReprocessor::~BoardReprocessor() = default;

//////////////////////////////////


TaskResult BoardReprocessor::redetectAll()
{
    return run([this](const Interrupted& interrupted) -> TaskResult
    {
        // Config and pipeline are re-read on every pass so a restart sees the latest settings.
        const std::shared_ptr<const DetectionSessionConfig> config = session_->config();
        if (!config)
            return { false, Log("No active detection session", Log::Level::ERR) };

        TaskResultP<std::shared_ptr<DetectionPipeline>> createRes = pipelines_->create(*config);
        if (!createRes.isSuccess())
            return { false, createRes.takeLogs()};

        std::shared_ptr<DetectionPipeline> pipeline = createRes.takePayload();

        DetectionMap::Info info = repository_->info();
        for (const auto& [id, image] : repository_->originalImages())
        {
            if (interrupted())
                break;

            if (!info.contains(id))
                continue;   // Removed in the meantime

            const DetectionOutcome outcome = pipeline->run(*image, std::to_string(id.get()));

            if (outcome.status == DetectionOutcome::Status::IMAGE_SIZE_MISMATCH)
                return { false, outcome.toLog() };      // Will fail for every image: abort

            if (!outcome.ok())
            {
                updateLogs(outcome.toLog());
                continue;
            }

            if (!repository_->replace(id, rebuildDetectionResult(info.at(id), outcome.board)))
                continue;   // Removed in the meantime

            sequence_->reEvaluateAll();
        }

        return true;
    });
}

TaskResult BoardReprocessor::reevaluateAll()
{
    return reevaluate([this](const std::shared_ptr<DetectionResult>& r)
    {
        return boardEvaluator_->evaluate(r->evaluatedBoard()->object());
    });
}

TaskResult BoardReprocessor::reevaluateAll(const std::string& pluginId)
{
    return reevaluate([this, &pluginId](const std::shared_ptr<DetectionResult>& r)
    {
        return boardEvaluator_->updateEvaluation(*r->evaluatedBoard(), pluginId);
    });
}

TaskResult BoardReprocessor::reevaluate(const EvaluateFn& evaluate)
{
    return run([&](const Interrupted& interrupted) -> TaskResult
    {
        for (const auto& [id, result] : repository_->info().getAll())
        {
            if (interrupted())
                break;

            const auto board = std::make_shared<EvaluatedBoard>(std::move(evaluate(result)));

            repository_->replace(id, rebuildDetectionResult(result, board));   // false => removed meanwhile
        }

        return true;
    });
}
