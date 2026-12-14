#include "MultiCameraDetectionOperationUtility.hpp"
#include <thread/Thread.hpp>
#include <ImageConverter.hpp>
#include "MultiCameraDetectionResultView.hpp"
#include <mvc/model/detection_calibration/multi_camera/detection/DetectionFrameSetResult.hpp>


MultiCameraDetectionOperationUtility::MultiCameraDetectionOperationUtility()
{
	worker_ = std::make_unique<Thread>();

    worker_->start();
}

////////////////////////////////////////////////////////////////////////////////////////////

void MultiCameraDetectionOperationUtility::cook(
    const EvaluatedFrameSetMap::Entry& frameSetRes,
    BoardRenderer::DrawOptions drawOptions)
{
   addCookTask();
   worker_->enqueueTask([this, frameSetRes, drawOptions = std::move(drawOptions)]() {

       try
       {
           storeLatestBoardResult(frameSetRes, drawOptions);
       }
       catch (...)
       {
           // TODO: attach logger
       }

       completeCookTask();

       });
}

void MultiCameraDetectionOperationUtility::cook(const std::shared_ptr<EvaluatedFrameSetSequence>& seqRes)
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

void MultiCameraDetectionOperationUtility::cook(
    const std::string& cameraId,
    const std::shared_ptr<EvaluatedBoardSequence>& seqRes)
{
    if (!seqRes)
        return;

    addCookTask();
    worker_->enqueueTask([this, cameraId, seqRes]() {

        try
        {
            storeLatestSequenceResults(cameraId, seqRes);
        }
        catch (...)
        {
            // TODO: attach logger
        }

        completeCookTask();

        });
}

std::optional<MultiCameraDetectionOperationUtility::Mail> MultiCameraDetectionOperationUtility::takeLatest()
{
   std::lock_guard<std::mutex> lock(latestMailMutex_);

   std::optional<Mail> tmp = std::move(latestMail_);

   latestMail_.reset();

   return tmp;
}

std::optional<MultiCameraDetectionOperationUtility::Mail> MultiCameraDetectionOperationUtility::takeHighPriority()
{
   std::lock_guard<std::mutex> lock(highPriorityMailMutex_);

   if (highPriorityMail_.empty())
   {
       return std::nullopt;
   }

   std::optional<MultiCameraDetectionOperationUtility::Mail> tmp = std::move(highPriorityMail_.front());

   highPriorityMail_.pop();

   return tmp;
}

std::uint32_t MultiCameraDetectionOperationUtility::getRunningCookTasks() const
{
   return cookTasks_.load();
}

bool MultiCameraDetectionOperationUtility::highPriorityEmpty()
{
   std::lock_guard<std::mutex> lock(highPriorityMailMutex_);
   return highPriorityMail_.empty();
}

////////////////////////////////////////////////////////////////////////////////////////////

void MultiCameraDetectionOperationUtility::addCookTask()
{
   ++cookTasks_;
}

void MultiCameraDetectionOperationUtility::completeCookTask()
{
   if (cookTasks_.load() > 0)
       --cookTasks_;
}

void MultiCameraDetectionOperationUtility::storeLatestBoardResult(
    const EvaluatedFrameSetMap::Entry& payload,
    const BoardRenderer::DrawOptions& drawOptions)
{
   try
   {
       const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& frameSet = payload.second->object()->frameSet();
       std::unordered_map<wxString, wxImage> frameSetConvImages;
       frameSetConvImages.reserve(frameSet.size());

       for (const auto& [camId, detRes] : frameSet)
       {
           frameSetConvImages.emplace(
               camId,
               ImageConverter::toWx(BoardRenderer::render(*detRes->evaluatedBoard()->object(), drawOptions))
           );
       }

       const bool isHighPriority = payload.second->object()->source() != DetectionResult::Source::CAMERA_LIVE;

       if (isHighPriority)
       {
           addHighPriorityMail({ std::make_shared<MultiCameraDetectionResultView>(payload, std::move(frameSetConvImages)), nullptr });
       }
       else
       {
           setLatestMail({ std::make_shared<MultiCameraDetectionResultView>(payload, std::move(frameSetConvImages)), nullptr });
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

void MultiCameraDetectionOperationUtility::storeLatestSequenceResults(const std::shared_ptr<EvaluatedFrameSetSequence>& payload)
{
    addHighPriorityMail({ nullptr, payload });
}

void MultiCameraDetectionOperationUtility::storeLatestSequenceResults(
    const std::string& cameraId,
    const std::shared_ptr<EvaluatedBoardSequence>& payload)
{
    addHighPriorityMail({ nullptr, nullptr, Mail::BoardSequence{ cameraId, payload } });
}

void MultiCameraDetectionOperationUtility::setLatestMail(Mail data)
{
   std::lock_guard<std::mutex> lock(latestMailMutex_);
   latestMail_ = std::move(data);
}

void MultiCameraDetectionOperationUtility::addHighPriorityMail(Mail data)
{
   std::lock_guard<std::mutex> lock(highPriorityMailMutex_);

   highPriorityMail_.push(std::move(data));
}
