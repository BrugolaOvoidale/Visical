#pragma once
#include <queue>
#include <mutex>
#include <calibration/BoardRenderer.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionMap.hpp>


// Forward declarations
class DetectionResultView;
class Thread;


/**
 * @brief Handles the processing ("cooking") of detection data into UI-ready views.
 *
 * This class manages the transformation of raw board and sequence results into
 * DetectionResultView objects. It supports asynchronous task tracking and
 * priority-based mailboxes for results.
 */
class DetectionOperationUtility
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
        /**
         * @brief Constructs a Mail package.
         * @param detResView Processed view data for the UI.
         * @param evalSeq The associated evaluated board sequence.
         */
        Mail(
            const std::shared_ptr<DetectionResultView>& detResView,
			const std::shared_ptr<EvaluatedBoardSequence>& evalSeq)
			: detResView_(detResView), evalSeq_(evalSeq)
        {}

        ~Mail() = default;

        /** @brief Returns the processed view data. */
		const std::shared_ptr<DetectionResultView>& detectionResultView() const { return detResView_; }

        /** @brief Returns the raw sequence data. */
		const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence() const { return evalSeq_; }

    private:
        std::shared_ptr<DetectionResultView> detResView_;

		std::shared_ptr<EvaluatedBoardSequence> evalSeq_;
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionOperationUtility();

    ~DetectionOperationUtility() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Processes a single board result for visualization. */
    void cook(
        const DetectionMap::Entry& boardRes,
        BoardRenderer::DrawOptions drawOptions
    );

    /** @brief Processes a full board sequence for visualization. */
    void cook(const std::shared_ptr<EvaluatedBoardSequence>& evalRes);

    /**
     * @brief Retrieves the most recently processed view and clears the slot.
     * @return Latest DetectionResultView, or std::nullopt if none available.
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
        const DetectionMap::Entry& payload,
        BoardRenderer::DrawOptions drawOptions
    );

    void storeLatestSequenceResults(const std::shared_ptr<EvaluatedBoardSequence>& payload);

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
