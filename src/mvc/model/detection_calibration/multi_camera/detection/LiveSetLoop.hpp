#pragma once
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <camera/ICameraProxy.hpp>
#include <camera/CameraStarter.hpp>
#include <camera_manager/CameraManager.hpp>
#include <frame_set/FrameSynchronizer.hpp>
#include "LiveFrameSetBuffer.hpp"
#include "SetLoopContext.hpp"
#include <message_logger/MessageLogSink.hpp>


/**
 * @brief Live workflow:
 *   cameras sync (CameraStarter) -> frame-set synchronizer -> every synced frame
 *   set is handed to the detectors -> results are joined (FrameSetCollector) ->
 *   the frame set goes to the live buffer, or is stored if auto-capture accepts it.
 *
 * It also reacts to cameras that stop grabbing on their own (abnormal stop).
 */
class LiveSetLoop : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    LiveSetLoop(
        SetLoopContext context,
        std::shared_ptr<CameraManager> cameraManager,
        const std::shared_ptr<LiveFrameSetBuffer>& liveBuffer,
        const std::atomic<bool>& autoCapture,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~LiveSetLoop();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Starts and syncs the cameras; the loop begins when they are ready.
     * @returns REJECTED if a camera is missing or the starter refuses (the caller
     * @param snap If true, takes a single snapshot instead of a continuous stream.
     * releases the session start).
     */
    TaskEnqueueResult start(
        const std::vector<std::string>& cameraIds,
        bool snap = false
    );

private:
    struct LoopState
    {
        std::optional<ActivityFlag::Scope> sessionOn;
        bool snap;
    };

    // Loop
    void liveStep();
    void snapStep();
    void step(const std::shared_ptr<LoopState>& state);
    void scheduleNext(const std::shared_ptr<LoopState>& state);
    void finalize(LoopState& state);
    bool tryCapture(const std::shared_ptr<EvaluatedFrameSet>& evalSet) const;

    // CameraStarter results
    void camerasSynced();
    void onCamerasSynced(const Message& message);

    void syncFailed(const Message& message);
    void onSyncFailed(const Message& message);

    // Synchronized frame sets
    void onSyncedFrameSet(const MessageP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>& message);
    void syncedFrameSet(const MessageP<std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>>& message);

    // Abnormal stop
    void detachStopGrabHandlers();
    void cameraStopGrab(const MessageTask& message);
    void onCameraStopGrab(const MessageTask& message);

private:
    SetLoopContext ctx_;

    std::shared_ptr<CameraManager> cameraManager_;

    std::shared_ptr<LiveFrameSetBuffer> liveBuffer_;

    const std::atomic<bool>& autoCapture_;

    std::atomic<bool> abnormalStop_{ false };

    std::unique_ptr<CameraStarter> starter_;

    FrameSynchronizer frameSynchronizer_;

    std::vector<ICameraProxy> cameras_;

    bool snap_{ false };
};
