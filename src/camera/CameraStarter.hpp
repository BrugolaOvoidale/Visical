#pragma once
#include <message_bus/MessageDispatcherProxy.hpp>
#include <camera/ICameraProxy.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Starts image acquisition on one or more cameras via the message bus.
 */
class CameraStarter : public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CameraStarter();

    ~CameraStarter();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Enqueues a task to start grabbing on multiple cameras.
     * @param cameras List of camera proxies to start.
     * @param timeout Operation timeout in milliseconds, or -1 for no timeout.
     * @return Result indicating whether the start task was enqueued.
     */
    TaskEnqueueResult start(
        std::vector<ICameraProxy> cameras,
        int timeout = -1
    );

    /**
     * @brief Enqueues a task to start grabbing on a single camera.
     * @param camera Camera proxy to start.
     * @param timeout Operation timeout in milliseconds, or -1 for no timeout.
     * @return Result indicating whether the start task was enqueued.
     */
    TaskEnqueueResult start(
        ICameraProxy camera,
        int timeout = -1
    );

private:
    // Starts acquisition across configured cameras with the given timeout.
    TaskEnqueueResult startCamerasGrab(int timeout);

    // Stops or cleans up active cameras and returns any resulting logs.
    std::vector<Log> cleanupCameras();

    // Marks the current task as completed and updates running state.
    void completeTask();


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    // Handles incoming camera start grab messages.
    void cameraStartGrab(const MessageTask& message);
    void onCameraStartGrab(const MessageTask& message);

    // Handles incoming camera stop grab messages.
    void cameraStopGrab(const MessageTask& message);
    void onCameraStopGrab(const MessageTask& message);

private:
    // Worker thread executing background camera operations.
    Thread worker_;

    // Active cameras mapped by camera identifier.
    std::unordered_map<std::string, ICameraProxy> cameras_;

    // Number of remaining cameras to start grab.
    size_t tasks_{ 0 };

    // True while camera start/acquisition work is running.
    std::atomic<bool> isRunning_{ false };
};