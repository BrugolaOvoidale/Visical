#pragma once
#include <memory>
#include <string>
#include <message_logger/MessageLogSink.hpp>
#include <camera/ICameraProxy.hpp>
#include <camera/CameraStarter.hpp>
#include <camera_manager/CameraManager.hpp>
#include "AutoCapture.hpp"
#include "DetectionPipeline.hpp"
#include "DetectionSession.hpp"
#include "LiveDetectionBuffer.hpp"

/**
 * @brief Everything that talks to a physical camera for the detection step:
 *  - starting / synchronizing a grab (CameraStarter),
 *  - the continuous live detection loop,
 *  - single snapshots,
 *  - reacting to "stop grabbing" requests coming from anywhere in the app.
 *
 * It decides nothing about sessions or storage: it uses DetectionSession for
 * the start/stop handshake, and feeds the LiveDetectionBuffer / AutoCapture.
 */
class CameraAcquisition : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    struct Hooks
    {
        /** Hands a captured snapshot to the model, which enqueues its detection task. */
        std::function<TaskEnqueueResult(const std::shared_ptr<const CvImage>&)> submitSnapshot;
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CameraAcquisition(
        const std::shared_ptr<CameraManager>& cameraManager,
        const std::shared_ptr<DetectionSession>& session,
        const std::shared_ptr<const DetectionPipelineFactory>& pipelines,
        const std::shared_ptr<LiveDetectionBuffer>& liveBuffer,
        const std::shared_ptr<AutoCaptureService>& autoCapture,
        const std::shared_ptr<IDetectionEvents>& events,
        TaskPoster post,
        Hooks hooks,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CameraAcquisition();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Starts (and syncs) the camera; the live loop begins once it is ready. */
    TaskEnqueueResult startLive(const std::string& cameraId);

    /** @brief Detects from the latest frame if the camera is grabbing, else takes a snapshot. */
    TaskEnqueueResult takeSnapshot(const std::string& cameraId);

private:
    // Live loop state; shared so the scheduled lambdas stay copyable.
    struct LiveLoop
    {
        ICameraProxy camera;
        std::shared_ptr<DetectionPipeline> pipeline;
        std::optional<ActivityFlag::Scope> sessionOn;
    };

    // Camera lookup
    TaskEnqueueResult connectedCamera(const std::string& cameraId, std::optional<ICameraProxy>& camera) const;

    TaskEnqueueResult beginLiveLoop(const std::string& cameraId);

    // Sync results (CameraStarter messages)
    void camerasSynced();
    void onCamerasSynced(const Message& message);

    void syncFailed(const Message& message);
    void onSyncFailed(const Message& message);

    // Live loop
    void liveStep(const std::shared_ptr<LiveLoop>& loop);
    void processLiveFrame(LiveLoop& loop, const std::shared_ptr<const CvImage>& frame);
    void scheduleNext(const std::shared_ptr<LiveLoop>& loop);
    void finalizeLoop(LiveLoop& loop);

    // Snapshot
    void onSnapshot(const TaskResultP<std::shared_ptr<const CvImage>>& result);
    void snapshotTaken(const TaskResultP<std::shared_ptr<const CvImage>>& result);

    // Stop-grab messages
    void onStopGrab(const MessageTask& message);
    void handleStopGrab(const MessageTask& message, bool requestedByUs);
    void detachStopGrabHandler(const std::string& cameraId);

private:
    std::shared_ptr<CameraManager> cameraManager_;

    std::shared_ptr<DetectionSession> session_;

    std::shared_ptr<const DetectionPipelineFactory> pipelines_;

    std::shared_ptr<LiveDetectionBuffer> liveBuffer_;

    std::shared_ptr<AutoCaptureService> autoCapture_;

    std::shared_ptr<IDetectionEvents> events_;

    TaskPoster post_;

    Hooks hooks_;

    std::unique_ptr<CameraStarter> starter_;
};
