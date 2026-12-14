#pragma once
#include <queue>
#include <mutex>
#include <atomic>
#include <calibration/BoardRenderer.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/EvaluatedFrameSetMap.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set_sequence/EvaluatedFrameSetSequence.hpp>
#include <gui_elements/opengl_canvas/OpenGLCanvas.hpp>


// Forward declarations
class MultiCameraDetectionResultView;
class Rig;
class Thread;


/**
* @brief Handles the processing ("cooking") of detection data into UI-ready views.
*
* This class manages the transformation of raw board and sequence results into
* MultiCameraDetectionResultView objects. It supports asynchronous task tracking,
* priority-based mailboxes for results.
*/
class MultiCameraDetectionOperationUtility
{
public:
   //-----------------------------------------------------------------------------
   // Utility classes
   //-----------------------------------------------------------------------------

   /**
    * @brief A container for transporting processed results between threads.
    * 
    * Stored data can be nullptr.
    */
   class Mail
   {
   public:
       struct BoardSequence
       {
           std::string cameraId;
           std::shared_ptr<EvaluatedBoardSequence> sequence;
       };

       /**
        * @brief Constructs a Mail package.
        * @param detResView Processed view data for the UI.
        * @param evalSeq The associated evaluated board sequence.
        */
       Mail(
           const std::shared_ptr<MultiCameraDetectionResultView>& detResView,
           const std::shared_ptr<EvaluatedFrameSetSequence>& evalFrameSetSeq,
           const std::optional<BoardSequence>& evalSeq = std::nullopt)
           : detResView_(detResView),
           evalFrameSetSeq_(evalFrameSetSeq),
           evalBoardSeq_(evalSeq)
       {}

       ~Mail() = default;

       /** @brief Returns the processed view data. */
	   const std::shared_ptr<MultiCameraDetectionResultView>& detectionResultView() const { return detResView_; }

       /** @brief Returns the raw sequence data. */
       const std::shared_ptr<EvaluatedFrameSetSequence>& evaluatedFrameSetSequence() const { return evalFrameSetSeq_; }

       /** @brief Returns the raw sequence data. */
       const std::optional<BoardSequence>& evaluatedBoardSequence() const { return evalBoardSeq_; }

   private:
       std::shared_ptr<MultiCameraDetectionResultView> detResView_;

       std::shared_ptr<EvaluatedFrameSetSequence> evalFrameSetSeq_;

       std::optional<BoardSequence> evalBoardSeq_;
   };


   //-----------------------------------------------------------------------------
   // Constructor/Destructor
   //-----------------------------------------------------------------------------

   MultiCameraDetectionOperationUtility();

   ~MultiCameraDetectionOperationUtility() = default;


   //-----------------------------------------------------------------------------
   // Class operators
   //-----------------------------------------------------------------------------

   /** @brief Processes a single board result for visualization. */
   void cook(
      const EvaluatedFrameSetMap::Entry& frameSetRes,
      BoardRenderer::DrawOptions drawOptions
   );

   /** @brief Processes a full frame set sequence for visualization. */
   void cook(const std::shared_ptr<EvaluatedFrameSetSequence>& evalRes);

   /** @brief Processes a full frame set sequence for visualization. */
   void cook(
       const std::string& cameraId,
       const std::shared_ptr<EvaluatedBoardSequence>& evalRes
   );

   /**
    * @brief Retrieves the most recently processed view and clears the slot.
    * @return Latest MultiCameraDetectionResultView, or std::nullopt if none available.
    */
   std::optional<Mail> takeLatest();

   /**
    * @brief Retrieves the next high-priority result from the queue.
    * @return The oldest high-priority result, or std::nullopt if the queue is empty.
    */
   std::optional<Mail> takeHighPriority();

   /** @brief Returns the number of currently active asynchronous cooking tasks. */
   std::uint32_t getRunningCookTasks() const;

   /** @brief Checks if the high-priority mailbox is empty. */
   bool highPriorityEmpty();

private:
   void addCookTask();

   void completeCookTask();

   void storeLatestBoardResult(
      const EvaluatedFrameSetMap::Entry& payload,
      const BoardRenderer::DrawOptions& drawOptions
   );

   void storeLatestSequenceResults(const std::shared_ptr<EvaluatedFrameSetSequence>& payload);

   void storeLatestSequenceResults(
       const std::string& cameraId,
       const std::shared_ptr<EvaluatedBoardSequence>& payload
   );

   void setLatestMail(Mail data);

   void addHighPriorityMail(Mail data);

private:
   std::unique_ptr<Thread> worker_;

   std::mutex latestMailMutex_;
   std::optional<Mail> latestMail_;

   std::mutex highPriorityMailMutex_;
   std::queue<Mail> highPriorityMail_;

   std::atomic<uint32_t> cookTasks_{ 0 };
};
