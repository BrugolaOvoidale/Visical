#include "CameraStarter.hpp"
#include <UtilityFunctions.hpp>
#include "CameraStarterMessages.hpp"


CameraStarter::CameraStarter()
{
    worker_.start();
}

CameraStarter::~CameraStarter() = default;

//////////////////////////////////////////////////////////////

TaskEnqueueResult CameraStarter::start(
    std::vector<ICameraProxy> cameras,
	int timeout)
{
    if (isRunning_.exchange(true))
        return TaskEnqueueResult::Status::ALREADY_ACTIVE;

    cameras_.clear();

    for (auto& cam : cameras)
    {
        std::string cameraId = cam.serial();

        cameras_.insert_or_assign(std::move(cameraId), std::move(cam));
    }

	return startCamerasGrab(timeout);
}

TaskEnqueueResult CameraStarter::start(
    ICameraProxy camera,
    int timeout)
{
    return start(std::vector<ICameraProxy>{ std::move(camera) }, timeout);
}

//////////////////////////////////////////////////////////////

TaskEnqueueResult CameraStarter::startCamerasGrab(int timeout)
{
	const size_t nCameras = cameras_.size();
    TaskEnqueueResult::Status enqueueStatus = TaskEnqueueResult::Status::NO_ERRORS;
    std::vector<Log> exitLogs;
    tasks_ = 0;

	size_t alreadyGrabbingCount = 0;
    for (auto& [_, cam] : cameras_)
    {
        if (!cam.isConnected())
        {
            enqueueStatus = TaskEnqueueResult::Status::REJECTED;

            exitLogs.push_back({ "Camera " + cam.serial() + " is not connected", Log::Level::ERR });

			break;
        }

        MessageDispatcherProxy camMsgDispatcher = cam.messageDispatcher();
        camMsgDispatcher.subscribe(MSG_STOP_GRABBING, &CameraStarter::onCameraStopGrab, this);

        if (!cam.isGrabbing())
        {
            camMsgDispatcher.subscribe(MSG_START_GRABBING, &CameraStarter::onCameraStartGrab, this);

            TaskEnqueueResult startGrabRes = cam.startGrab(timeout);

            UtilityFunctions::moveInto(startGrabRes.takeLogs(), exitLogs);
        }
        else
        {
            ++alreadyGrabbingCount;
        }
    }

    if (enqueueStatus == TaskEnqueueResult::Status::REJECTED)
    {
        isRunning_.store(false);

        std::vector<Log> cleanupLogs = cleanupCameras();

        UtilityFunctions::moveInto(cleanupLogs, exitLogs);
    }
    else if (alreadyGrabbingCount == nCameras)
    {
        isRunning_.store(false);
        
        enqueueStatus = TaskEnqueueResult::Status::ALREADY_DONE;
    }
    else
    {
        tasks_ = nCameras;
    }

    return { enqueueStatus, std::move(exitLogs) };
}

std::vector<Log> CameraStarter::cleanupCameras()
{
    std::vector<Log> exitLogs;

    for (auto& [camId, cam] : cameras_)
    {
        MessageDispatcherProxy camMsgDispatcher = cam.messageDispatcher();
        camMsgDispatcher.unsubscribe(MSG_START_GRABBING, &CameraStarter::onCameraStartGrab, this);
        camMsgDispatcher.unsubscribe(MSG_STOP_GRABBING, &CameraStarter::onCameraStopGrab, this);

        TaskEnqueueResult stopGrabRes = cam.stopGrab();

        UtilityFunctions::moveInto(stopGrabRes.takeLogs(), exitLogs);
    }

    return exitLogs;
}

void CameraStarter::completeTask()
{
    if (tasks_ > 0)
        --tasks_;
}

void CameraStarter::cameraStartGrab(const MessageTask& message)
{
    const MessageTaskBody& body = message.body();

    switch (body.status())
    {
        case MessageTaskBody::TaskStatus::REJECTED:
        case MessageTaskBody::TaskStatus::PENDING:
        case MessageTaskBody::TaskStatus::STARTED:
            break;

        case MessageTaskBody::TaskStatus::SUCCESS:
        {
            const std::string cameraId = body.context().getAttribute<std::string>(CAM_SERIAL);

            // CameraStarter should react to camera start grabbing ONLY if someone called 'start()'
            // otherwise it means other parties started its acquisition, and CameraStarter should not care
            try
            {
                cameras_.at(cameraId).messageDispatcher().unsubscribe(MSG_START_GRABBING, &CameraStarter::onCameraStartGrab, this);
            }
            catch (const std::exception& ex)
            {
                // publish fail
                publish(
                    MessageBody(MSG_SYNCED_CAMERAS_FAIL, {}, { Log{ ex.what(), Log::Level::ERR } })
                );

                return;
            }
            catch (...)
            {
                // publish fail
                publish(
                    MessageBody(MSG_SYNCED_CAMERAS_FAIL, {}, { Log{ "Unknown exception", Log::Level::ERR}})
                );

                return;
            }

            completeTask();

            if (tasks_ == 0 && isRunning_.load())
            {
                isRunning_.store(false);

                for (const auto& [camId, cam] : cameras_)
                {
                    cam.messageDispatcher().unsubscribe(MSG_STOP_GRABBING, &CameraStarter::onCameraStopGrab, this);
                }

                // publish success
                publish(MessageBody(MSG_SYNCED_CAMERAS_SUCCESS));
            }

            break;
        }

        case MessageTaskBody::TaskStatus::FAIL:
        {
            const std::string cameraId = body.context().getAttribute<std::string>(CAM_SERIAL);

            cameras_.at(cameraId).messageDispatcher().unsubscribe(MSG_START_GRABBING, &CameraStarter::onCameraStartGrab, this);

            std::vector<Log> exitLogs = cleanupCameras();

            exitLogs.emplace_back("Camera " + cameraId + " : failed to starting camera grab", Log::Level::ERR);

            isRunning_.store(false);

            // publish fail
            publish(
                MessageBody(MSG_SYNCED_CAMERAS_FAIL, {}, std::move(exitLogs))
            );

            break;
        }
    }
}

void CameraStarter::onCameraStartGrab(const MessageTask& message)
{
    worker_.enqueueTask(&CameraStarter::cameraStartGrab, this, message);
}

void CameraStarter::cameraStopGrab(const MessageTask& message)
{
    std::vector<Log> exitLogs = cleanupCameras();

    const std::string cameraId = message.body().context().getAttribute<std::string>(CAM_SERIAL);

    exitLogs.emplace_back("Camera " + cameraId + " stopped its grab", Log::Level::ERR);


    isRunning_.store(false);

    // publish fail
    publish(
        MessageBody(MSG_SYNCED_CAMERAS_FAIL, {}, std::move(exitLogs))
    );
}

void CameraStarter::onCameraStopGrab(const MessageTask& message)
{
    worker_.enqueueTask(&CameraStarter::cameraStopGrab, this, message);
}