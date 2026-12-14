#include "DetectionOperationUtility.hpp"
#include <execution>
#include <thread/Thread.hpp>
#include <cv/CvPainter.hpp>
#include <ImageConverter.hpp>
#include <evaluator/EvaluationResult.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/EvaluatedBoard.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/BoardSizeCheck/BoardSizeCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/ContrastCheck/ContrastCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/FocusCheck/FocusCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/IlluminationCheck/IlluminationCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/plugins/OverexposureCheck/OverexposureCheck.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/plugins/BoardsFOVCoverageCheck/BoardsFOVCoverageCheck.hpp>
#include "DetectionResultView.hpp"


DetectionOperationUtility::DetectionOperationUtility()
{
	worker_ = std::make_unique<Thread>();

    worker_->start();
}

////////////////////////////////////////////////////////////////////////////////////////////

void DetectionOperationUtility::cook(
    const DetectionMap::Entry& boardRes,
    BoardRenderer::DrawOptions drawOptions)
{
    if (!boardRes.second)
        return;

    addCookTask();
    worker_->enqueueTask([this, boardRes, drawOptions = std::move(drawOptions)]() {

        try
        {
            storeLatestBoardResult(boardRes, drawOptions);
        }
        catch (...)
        {
            // TODO: attach logger
        }

        completeCookTask();

        });
}

void DetectionOperationUtility::cook(const std::shared_ptr<EvaluatedBoardSequence>& seqRes)
{
    if (!seqRes)
        return;

    addCookTask();
    worker_->enqueueTask([this, seqRes]() {

        try
        {
            storeLatestSequenceResults(seqRes);
        }
        catch (...)
        {
            // TODO: attach logger
        }

        completeCookTask();

        });
}

std::optional<DetectionOperationUtility::Mail> DetectionOperationUtility::takeLatest()
{
    std::lock_guard<std::mutex> lock(latestMailMutex_);

    std::optional<Mail> tmp = std::move(latestMail_);

    latestMail_.reset();

    return tmp;
}

std::optional<DetectionOperationUtility::Mail> DetectionOperationUtility::takeHighPriority()
{
    std::lock_guard<std::mutex> lock(highPriorityMailMutex_);

    if (highPriorityMail_.empty())
    {
        return std::nullopt;
    }

    std::optional<DetectionOperationUtility::Mail> tmp = std::move(highPriorityMail_.front());

    highPriorityMail_.pop();

    return tmp;
}

std::uint32_t DetectionOperationUtility::getRunningCookTasks() const
{
    return cookTasks_.load();
}

bool DetectionOperationUtility::highPriorityEmpty()
{
    std::lock_guard<std::mutex> lock(highPriorityMailMutex_);
    return highPriorityMail_.empty();
}

////////////////////////////////////////////////////////////////////////////////////////////

void DetectionOperationUtility::addCookTask()
{
    ++cookTasks_;
}

void DetectionOperationUtility::completeCookTask()
{
    if (cookTasks_.load() > 0)
        --cookTasks_;
}

void DetectionOperationUtility::storeLatestBoardResult(
    const DetectionMap::Entry& payload,
    BoardRenderer::DrawOptions drawOptions)
{
    try
    {
        wxImage convImage = ImageConverter::toWx(
            BoardRenderer::render(*payload.second->evaluatedBoard()->object(), drawOptions)
        );

        std::shared_ptr<DetectionResultView> boardResView = std::make_shared<DetectionResultView>(
            payload,
            convImage
        );

        const bool isHighPriority = payload.second->source() != DetectionResult::Source::CAMERA_LIVE;

        if (isHighPriority)
        {
            addHighPriorityMail({ boardResView, nullptr });
        }
        else
        {
            setLatestMail({ boardResView, nullptr });
        }
    }
    catch (const std::exception& ex)
    {
        auto err = ex.what();
        bool b = false;
    }
    //catch (...)
    //{
    //    // TODO: attach logger
    //}
}

void DetectionOperationUtility::storeLatestSequenceResults(const std::shared_ptr<EvaluatedBoardSequence>& payload)
{
    addHighPriorityMail({ nullptr, payload });
}

void DetectionOperationUtility::setLatestMail(Mail data)
{
    std::lock_guard<std::mutex> lock(latestMailMutex_);
    latestMail_ = std::move(data);
}

void DetectionOperationUtility::addHighPriorityMail(Mail data)
{
    std::lock_guard<std::mutex> lock(highPriorityMailMutex_);

    highPriorityMail_.push(data);
}
