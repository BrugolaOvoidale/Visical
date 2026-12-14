#pragma once
#include <atomic>
#include "DetectionRepository.hpp"
#include "SequenceEvaluationService.hpp"


/** @brief Automatically stores live boards that improve the evaluation. */
class AutoCaptureService
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    AutoCaptureService(
        const std::shared_ptr<DetectionRepository>& repository,
        const std::shared_ptr<SequenceEvaluationService>& sequence
    );

    ~AutoCaptureService();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    void setEnabled(bool enabled);

    bool enabled() const;

    /** @returns true if the board was stored. */
    bool tryCapture(
        const std::shared_ptr<EvaluatedBoard>& evalBoard,
        const std::shared_ptr<const CvImage>& original
    );

private:
    std::shared_ptr<DetectionRepository> repository_;

    std::shared_ptr<SequenceEvaluationService> sequence_;

    std::atomic<bool> enabled_{ false };
};
