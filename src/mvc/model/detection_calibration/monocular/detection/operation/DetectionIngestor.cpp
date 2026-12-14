#include "DetectionIngestor.hpp"

DetectionIngestor::DetectionIngestor(
    const std::shared_ptr<DetectionSession>& session,
    const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
    const std::shared_ptr <DetectionRepository>& repository,
    const std::shared_ptr<SequenceEvaluationService>& sequence,
    const std::shared_ptr<LiveDetectionBuffer>& liveBuffer)
    : session_(session),
      pipelines_(pipelines),
      repository_(repository),
      sequence_(sequence),
      liveBuffer_(liveBuffer)
{
}

DetectionIngestor::~DetectionIngestor() = default;

/////////////////////////////////////////////////

TaskResult DetectionIngestor::ingestFiles(const std::vector<std::string>& filePaths)
{
    [[maybe_unused]] std::optional<ActivityFlag::Scope> sessionOn = session_->beginActivity();

    if (filePaths.empty())
        return fail(Log("Images path is empty", Log::Level::ERR));

    std::shared_ptr<const DetectionSessionConfig> config;
    std::string error;
    TaskResultP<std::shared_ptr<DetectionPipeline>> pipeline = openPipeline(config);
    if (!pipeline.isSuccess())
        return fail(pipeline.takeLogs());

    session_->markStarted();

    for (const std::string& path : filePaths)
    {
        std::shared_ptr<const CvImage> original;
        try
        {
            original = std::make_shared<const CvImage>(path);
        }
        catch (const std::exception& ex)
        {
            return fail(Log("Error loading '" + path + "' -> " + ex.what(), Log::Level::ERR));
        }

        DetectionOutcome outcome = pipeline.getPayload()->run(*original, path);
        if (!outcome.ok())
            return fail(outcome.toLog());

        if (session_->consumeStopRequest())
            break;

        repository_->insert(std::make_shared<DetectionResultFile>(std::move(outcome.board), path), std::move(original));
        sequence_->reEvaluateAll();
    }

    return true;
}

TaskResult DetectionIngestor::ingestSnapshot(const std::shared_ptr<const CvImage>& image)
{
    [[maybe_unused]] std::optional<ActivityFlag::Scope> sessionOn = session_->beginActivity();

    if (!image)
        return fail(Log("Image is nullptr", Log::Level::ERR));

    std::shared_ptr<const DetectionSessionConfig> config;
    TaskResultP<std::shared_ptr<DetectionPipeline>> pipeline = openPipeline(config);
    if (!pipeline.isSuccess())
        return fail(pipeline.takeLogs());

    session_->markStarted();

    const DetectionOutcome outcome = pipeline.getPayload()->run(*image);
    if (!outcome.ok())
        return fail(outcome.toLog());

    if (!session_->consumeStopRequest())
    {
        repository_->insert(std::make_shared<DetectionResultSnap>(outcome.board), image);
        sequence_->reEvaluateAll();
    }

    return true;
}

TaskResult DetectionIngestor::ingestSyncedFrame(const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet)
{
    [[maybe_unused]] std::optional<ActivityFlag::Scope> sessionOn = session_->beginActivity();

    std::shared_ptr<const DetectionSessionConfig> config;
    TaskResultP<std::shared_ptr<DetectionPipeline>> pipeline = openPipeline(config);
    if (!pipeline.isSuccess())
        return fail(pipeline.takeLogs());

    session_->markStarted();

    const auto frame = frameSet ? frameSet->get(config->cameraId) : std::nullopt;
    if (!frame.has_value())
        return fail(Log("Frame for camera " + config->cameraId + " not in set", Log::Level::ERR));

    const std::shared_ptr<const CvImage> original = frame.value();

    const DetectionOutcome outcome = pipeline.getPayload()->run(*original);
    if (!outcome.ok())
        return fail(outcome.toLog());

    liveBuffer_->push(std::make_shared<DetectionResultLive>(outcome.board), original);
    return true;
}

/////////////////////////////////////////////////

TaskResult DetectionIngestor::fail(std::vector<Log> reason) const
{
    // Whatever the failure point, the session must not be left "starting" or "stopping".
    session_->abortStart();

    return { false, std::move(reason) };
}

TaskResult DetectionIngestor::fail(Log reason) const
{
    return fail(std::vector<Log>{ std::move(reason) });
}

TaskResultP<std::shared_ptr<DetectionPipeline>> DetectionIngestor::openPipeline(std::shared_ptr<const DetectionSessionConfig>& config) const
{
    config = session_->config();
    if (!config)
    {
        return {
            std::nullopt,
            { "No active detection session", Log::Level::ERR }
        };
    }

    return pipelines_->create(*config);
}