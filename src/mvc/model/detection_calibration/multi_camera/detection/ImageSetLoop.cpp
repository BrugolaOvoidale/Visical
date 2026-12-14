#include "ImageSetLoop.hpp"
#include <algorithm>
#include <stdexcept>


ImageSetLoop::ImageSetLoop(
    SetLoopContext context,
    const std::shared_ptr<Logger>& logger)
    : LogSink(logger),
    ctx_(std::move(context))
{
}

ImageSetLoop::~ImageSetLoop() = default;

//////////////////////////////////////////////////

void ImageSetLoop::validate(
    const std::unordered_map<std::string, std::vector<std::string>>& images,
    const std::vector<std::string>& rigCameraIds)
{
    if (images.size() < 2)
        throw std::invalid_argument("Rig must have at least two cameras");

    const size_t refSize = images.begin()->second.size();

    for (const auto& [camId, paths] : images)
    {
        if (paths.size() != refSize)
            throw std::invalid_argument("Each camera must have the same number of images");

        if (std::find(rigCameraIds.begin(), rigCameraIds.end(), camId) == rigCameraIds.end())
            throw std::invalid_argument(camId + " not in the rig");
    }

    if (images.size() != rigCameraIds.size())
        throw std::invalid_argument("Provided rig is different from current working rig");
}

void ImageSetLoop::begin(const std::unordered_map<std::string, std::vector<std::string>>& images)
{
    queues_.clear();
    for (const auto& [camId, paths] : images)
    {
        std::queue<std::string> queue;
        for (const auto& p : paths)
            queue.push(p);
        queues_[camId] = std::move(queue);
    }

    ctx_.events->imageSetPending();

    ctx_.post([this]
    {
        ctx_.events->imageSetStarted();

        ctx_.session->markStarted();

        auto state = std::make_shared<LoopState>();
        state->sessionOn = ctx_.session->beginActivity();

        startNextImages();
        scheduleNext(state);
    });
}

void ImageSetLoop::reset()
{
    queues_.clear();
}

void ImageSetLoop::startNextImages()
{
    for (auto& [camId, paths] : queues_)
    {
        const std::string image = std::move(paths.front());
        paths.pop();

        const auto detector = ctx_.detectors->get(camId);

        TaskEnqueueResult res = detector
            ? detector->startFileSession(camId, { image })
            : TaskEnqueueResult{ TaskEnqueueResult::Status::REJECTED, { "No detector for camera " + camId, Log::Level::ERR } };

        if (res.getStatus() != TaskEnqueueResult::Status::NO_ERRORS)
        {
            // This camera will never answer: mark it failed so the loop does not wait forever.
            updateLogs(res.takeLogs());

            ctx_.collector->fill(camId, nullptr);
        }
    }
}

void ImageSetLoop::step(const std::shared_ptr<LoopState>& state)
{
    if (!ctx_.collector->allFilled())
    {
        scheduleNext(state);
        return;
    }

    ctx_.currentFrameSet->set(std::make_shared<FrameSetMetadata>());

    const std::shared_ptr<EvaluatedFrameSet> evalSet = ctx_.assembler->evaluate(
        std::make_shared<DetectionFrameSetResult>(ctx_.currentFrameSet->get(), ctx_.collector->drain(), DetectionResult::Source::FILE)
    );

    ctx_.repository->insert(evalSet);
    ctx_.sequence->reEvaluateAll();

    const bool end = queues_.empty() || queues_.begin()->second.empty();
    if (end)
        ctx_.session->requestStop();
    else
        startNextImages();

    scheduleNext(state);
}

void ImageSetLoop::scheduleNext(const std::shared_ptr<LoopState>& state)
{
    if (!ctx_.session->stopRequested())
        ctx_.post([this, state] { step(state); });
    else
        finalize(*state);
}

void ImageSetLoop::finalize(LoopState& state)
{
    ctx_.session->clearStopRequest();
    ctx_.collector->clear();     // A stop mid-set must not leave stale results for the next session
    queues_.clear();

    state.sessionOn.reset();

    ctx_.events->imageSetSucceeded();
}
