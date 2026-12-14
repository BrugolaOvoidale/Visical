#pragma once
#include <vector>
#include <frame_set/FrameSynchronizer.hpp>
#include "DetectionPipeline.hpp"
#include "DetectionSession.hpp"
#include "DetectionRepository.hpp"
#include "LiveDetectionBuffer.hpp"
#include "SequenceEvaluationService.hpp"

/**
 * @brief Detection workflows for finite inputs: a list of files, one snapshot,
 * one synchronized frame. Each method is the body of one worker task.
 *
 * (Continuous live detection is camera-bound and lives in CameraAcquisition.)
 */
class DetectionIngestor
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionIngestor(
        const std::shared_ptr<DetectionSession>& session,
        const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
        const std::shared_ptr <DetectionRepository>& repository,
        const std::shared_ptr<SequenceEvaluationService>& sequence,
        const std::shared_ptr<LiveDetectionBuffer>& liveBuffer
    );

    ~DetectionIngestor();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Persists one result per image, re-evaluating the sequence after each. */
    TaskResult ingestFiles(const std::vector<std::string>& filePaths);

    /** @brief Persists a single result. */
    TaskResult ingestSnapshot(const std::shared_ptr<const CvImage>& image);

    /** @brief Puts the result in the volatile live buffer (nothing is persisted). */
    TaskResult ingestSyncedFrame(const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet);

private:
    TaskResult fail(std::vector<Log> reason) const;
    TaskResult fail(Log reason) const;

    TaskResultP<std::shared_ptr<DetectionPipeline>> openPipeline(std::shared_ptr<const DetectionSessionConfig>& config) const;

private:
    std::shared_ptr<DetectionSession> session_;

    std::shared_ptr<const DetectionPipelineFactory> pipelines_;

    std::shared_ptr<DetectionRepository> repository_;

    std::shared_ptr<SequenceEvaluationService> sequence_;

    std::shared_ptr<LiveDetectionBuffer> liveBuffer_;
};
