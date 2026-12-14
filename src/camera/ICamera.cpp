#include "ICamera.hpp"
#include <UtilityFunctions.hpp>
#include <parameter/ParameterUtils.hpp>


constexpr int MAX_CONSECUTIVE_GRAB_FAILS = 3;

class SoftwareParameters : public ParameterOwner, public std::enable_shared_from_this<SoftwareParameters>
{
public:
    SoftwareParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params = {}) { initParameters(params); }

private:
    std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override
    {
        return std::static_pointer_cast<const ParameterOwner>(
            std::static_pointer_cast<const SoftwareParameters>(shared_from_this())
        );
    }
};

// Concrete implementation of ICamera used to provide a read-only interface to a ICamera.
class ICameraInfoImpl : public ICameraInfo
{
public:
    ICameraInfoImpl(const std::shared_ptr<const ICamera>& cam)
        : cam_(cam)
    {
    }

    std::shared_ptr<ParameterOwnerInfo> getParameterOwnerView() const
    {
        return cam_->getParameterOwnerView();
    }

    bool isDetected() const
    {
        return cam_->isDetected();
    }

    bool isConnected() const
    {
        return cam_->isConnected();
    }

    bool isGrabbing() const
    {
        return cam_->isGrabbing();
    }

    bool disconnectionRequested() const
    {
        return cam_->disconnectionRequested();
    }

    CameraState state() const
    {
        return cam_->state();
    }

    bool areParametersPersistent() const
    {
        return cam_->areParametersPersistent();
    }

    const std::string& interfaceId() const
    {
        return cam_->interfaceId();
    }

    const std::string& serial() const
    {
        return cam_->serial();
    }

    CameraInterface interfaceType() const
    {
        return cam_->interfaceType();
    }

private:
    std::shared_ptr<const ICamera> cam_;
};

//////////////////////////////////////////////

ICamera::ICamera(
    const std::string& serialNmb,
    const std::string& interfaceId,
    CameraInterface interfaceType)
    : serialNumber_(serialNmb),
    interfaceId_(interfaceId),
    interfaceType_(interfaceType)
{
    imageBuffer_ = std::make_unique<Buffer<std::shared_ptr<const CvImage>>>(
        std::make_unique<CountLimitPolicy<std::shared_ptr<const CvImage>>>(MAX_BUFFER_SIZE)
    );
}

ICamera::~ICamera()
{
    // TODO: log?
    /*TaskResult shutdownRes = */shutdown();
}

//////////////////////////////////////////////

TaskResult ICamera::shutdown()
{
    //TODO: class-wide flag for camera dead -> cannot call "setters"

    std::optional<ActivityFlag::Scope> scope = shuttingDown_.tryScope();
    if (!scope)
    {
        return { false, { "Already trying to shutting down", Log::Level::INFO } };
    }

    MessageTaskScoped msg(MSG_SHUTDOWN_CAMERA, msgDispatcher_, { { CAM_SERIAL, serial() } });

    msg.start();

    std::vector<Log> exitLogs;
    bool workerDown = false;

    if (isGrabbing() || startingGrab_.active())
    {
        // Safe here: shutdown() is never called from the worker thread.
        TaskResult res = stopGrabSync();
        UtilityFunctions::moveInto(res.takeLogs(), exitLogs);

        if (isGrabbing())
        {
            // The loop did not stop in time. Kill the worker so the loop cannot run any more,
            // then finalize ourselves: from now on we are the only thread touching the camera.
            AsyncWorker::shutdown();
            workerDown = true;

            finalizeGrabLoop();
        }
    }

    if (isConnected())
    {
        // doDisconnect() already performs the state transition on success.
        TaskResult res = disconnectSync();
        UtilityFunctions::moveInto(res.takeLogs(), exitLogs);

        if (isConnected())
        {
            try
            {
                disconnectedState();
            }
            catch (const std::logic_error& ex)
            {
                exitLogs.push_back({ std::string("State transition error: ") + ex.what(), Log::Level::ERR });
            }
        }
    }

    if (!workerDown)
    {
        AsyncWorker::shutdown();
    }

    scope.reset();

    msg.complete(exitLogs);

    return { true, std::move(exitLogs) };
}

TaskEnqueueResult ICamera::check()
{
    enqueueMessageTask(
        MSG_CHECK_CAMERA,
        { { CAM_SERIAL, serial() } },
        &ICamera::doCheck,
        this
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult ICamera::connect()
{
    if (!isDetected())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera not detected", Log::Level::ERR } };
    }

    if (isConnected())
    {
        return { TaskEnqueueResult::Status::ALREADY_DONE, { "Camera already connected",  Log::Level::INFO } };
    }

    std::optional<ActivityFlag::Scope> scope = connecting_.tryScope();
    if (!scope)
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to connect", Log::Level::INFO } };
    }

    enqueueMessageTask(
        MSG_CONNECT_CAMERA,
        { { CAM_SERIAL, serial() } },
        &ICamera::doConnect,
        this,
        std::move(scope)
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

void ICamera::clearBuffer()
{
    std::unique_lock<std::shared_mutex> lock(bufferMutex_);

    imageBuffer_->clear();
}

TaskEnqueueResult ICamera::disconnect()
{
    if (isGrabbing() || startingGrab_.active())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Cannot disconnect while grabbing", Log::Level::ERR } };
    }

    if (!isConnected())
    {
        return { TaskEnqueueResult::Status::ALREADY_DONE, { "Camera is not connected", Log::Level::INFO } };
    }

    std::optional<ActivityFlag::Scope> scope = disconnecting_.tryScope();
    if (!scope)
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to disconnect", Log::Level::INFO } };
    }

    enqueueMessageTask(
        MSG_DISCONNECT_CAMERA,
        { { CAM_SERIAL, serial() } },
        &ICamera::doDisconnect,
        this,
        std::move(scope)
    );

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult ICamera::startGrab(int timeout)
{
    if (shuttingDown_.active())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera is shutting down", Log::Level::ERR } };
    }

    if (!isConnected())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera is not connected", Log::Level::ERR } };
    }

    if (disconnecting_.active())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Cannot start grab while disconnecting", Log::Level::ERR } };
    }

    if (isGrabbing())
    {
        return { TaskEnqueueResult::Status::ALREADY_DONE, { "Already grabbing", Log::Level::INFO } };
    }

    std::optional<ActivityFlag::Scope> scope = startingGrab_.tryScope();
    if (!scope)
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to start grab", Log::Level::INFO } };
    }

    // Defensive: a leftover stop request would kill the new loop immediately.
    // (A stop requested from now on is kept: see stopGrab()).
    requestStopGrabbing_.store(false);

    MessageTaskScoped msg(MSG_START_GRABBING, msgDispatcher_, { { CAM_SERIAL, serial() } });

    worker_.enqueueTask([this, timeout, msg = std::move(msg), scope = std::move(scope)]() mutable {

        msg.start();

        std::vector<Log> exitLogs;
        bool captureStarted = false;

        // Every failure path ends here. The flags are released BEFORE listeners are notified.
        auto abortStart = [&]() {
            if (captureStarted)
            {
                try
                {
                    TaskResult stopRes = stopFrameCapture();
                    UtilityFunctions::moveInto(stopRes.takeLogs(), exitLogs);
                }
                catch (...)
                {
                    exitLogs.push_back({ "Exception while stopping frame capture", Log::Level::ERR });
                }
            }

            requestStopGrabbing_.store(false);   // a stop requested during a failed start is moot
            scope.reset();

            msg.abort(std::move(exitLogs));
            };

        auto runStart = [&]() -> bool {

            TaskResult setAcqModeRes = setAcquisitionMode(AcquisitionMode::CONTINUOUS);
            UtilityFunctions::moveInto(setAcqModeRes.takeLogs(), exitLogs);
            if (!setAcqModeRes.isSuccess())
            {
                return false;
            }

            TaskResult startRes = startFrameCapture();
            UtilityFunctions::moveInto(startRes.takeLogs(), exitLogs);
            if (!startRes.isSuccess())
            {
                return false;
            }
            captureStarted = true;

            // Test if camera can grab images
            TaskResultP<std::shared_ptr<const CvImage>> result = acquireFrame(timeout);

            UtilityFunctions::moveInto(result.takeLogs(), exitLogs);

            if (!result.isSuccess())
            {
                return false;
            }

            // So the buffer can have at least one image ready
            addImageToBuffer(result.getPayload());

            try
            {
                grabState();
            }
            catch (const std::logic_error& ex)
            {
                // Hardware is acquiring but the state would say otherwise: undo instead of lying.
                exitLogs.push_back(
                    { std::string("State transition error: ") + ex.what(), Log::Level::ERR }
                );
                return false;
            }

            return true;
            };

        bool ok = false;
        try
        {
            ok = runStart();
        }
        catch (const std::exception& ex)
        {
            exitLogs.push_back({ std::string("Exception while starting grab: ") + ex.what(), Log::Level::ERR });
        }
        catch (...)
        {
            exitLogs.push_back({ "Unknown exception while starting grab", Log::Level::ERR });
        }

        if (!ok)
        {
            abortStart();
            return;
        }

        scope.reset();   // flag -> false BEFORE the listener can be notified

        msg.complete(std::move(exitLogs));

        // If a stop was requested while starting, this goes straight to finalizeGrabLoop().
        scheduleNextGrab(timeout);
        });

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult ICamera::stopGrab()
{
    // Read BEFORE isGrabbing(): grabState() always happens before the start flag is released,
    // so "not starting && not grabbing" really means there is nothing to stop.
    const bool starting = startingGrab_.active();

    if (!starting && !isGrabbing())
    {
        if (!isConnected())
        {
            return { TaskEnqueueResult::Status::REJECTED, { "Camera is not connected", Log::Level::ERR } };
        }

        return { TaskEnqueueResult::Status::ALREADY_DONE, { "Camera is not grabbing", Log::Level::INFO } };
    }

    // If a start is still in flight this is a "pending stop": the loop will finalize
    // as soon as it has started, instead of the request being lost.
    if (requestStopGrabbing_.exchange(true))
    {
        return { TaskEnqueueResult::Status::ALREADY_ACTIVE, { "Already trying to stop grab", Log::Level::INFO } };
    }

    return TaskEnqueueResult::Status::NO_ERRORS;
}

TaskEnqueueResult ICamera::takeSnapshot(
    std::move_only_function<void(const TaskResultP<std::shared_ptr<const CvImage>>&)> func,
    int timeout)
{
    if (!isConnected())
    {
        return { TaskEnqueueResult::Status::REJECTED, { "Camera is not connected", Log::Level::ERR } };
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout);

    // Always decided ON the worker thread. The grab loop, finalizeGrabLoop() and this task are
    // serialized there, so a request can never be queued for a loop that is already gone,
    // and a single-frame snapshot can never interleave with a running continuous grab.
    worker_.enqueueTask(
        [this, func = std::move(func), timeout, deadline]() mutable
        {
            if (isGrabbing())
            {
                std::lock_guard lock(snapshotRequestsMutex_);

                snapshotRequests_.push_back({ std::move(func), deadline });

                return;
            }

            doTakeSnapshot(std::move(func), timeout);
        });

    return TaskEnqueueResult::Status::NO_ERRORS;
}

std::shared_ptr<const CvImage> ICamera::getLatestFrame() const
{
    std::unique_lock<std::shared_mutex> lock(bufferMutex_); // Acquire exclusive (write) lock

    return imageBuffer_->back().value_or(nullptr);
}

std::vector<std::shared_ptr<const CvImage>> ICamera::getFramesBuffer() const
{
    std::unique_lock<std::shared_mutex> lock(bufferMutex_); // Acquire exclusive (write) lock

    return imageBuffer_->items();
}

TaskResult ICamera::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    const std::string& value)
{
    bool success = false;
    std::vector<Log> exitLogs;

    if (softwareParameters_->getParameter(paramId, categoryId))
    {
        TaskResult res = softwareParameters_->setParameter(paramId, categoryId, value);

        exitLogs = res.takeLogs();
        success = res.isSuccess();
    }
    else
    {
        TaskResult sdkRes = setStringParameter(paramId, categoryId, value);

        exitLogs = sdkRes.takeLogs();
        success = sdkRes.isSuccess();
    }

    if (success)
    {
        TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);
        UtilityFunctions::moveInto(result.takeLogs(), exitLogs);
    }

    return { success, std::move(exitLogs) };
}

TaskResult ICamera::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    int value)
{
    bool success = false;
    std::vector<Log> exitLogs;

    if (softwareParameters_->getParameter(paramId, categoryId))
    {
        TaskResult res = softwareParameters_->setParameter(paramId, categoryId, value);

        exitLogs = res.takeLogs();
        success = res.isSuccess();
    }
    else
    {
        TaskResult sdkRes = setIntParameter(paramId, categoryId, value);

        exitLogs = sdkRes.takeLogs();
        success = sdkRes.isSuccess();
    }

    if (success)
    {
        TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);
        UtilityFunctions::moveInto(result.takeLogs(), exitLogs);
    }

    return { success, std::move(exitLogs) };
}

TaskResult ICamera::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    double value)
{
    bool success = false;
    std::vector<Log> exitLogs;

    if (softwareParameters_->getParameter(paramId, categoryId))
    {
        TaskResult res = softwareParameters_->setParameter(paramId, categoryId, value);

        exitLogs = res.takeLogs();
        success = res.isSuccess();
    }
    else
    {
        TaskResult sdkRes = setDoubleParameter(paramId, categoryId, value);

        exitLogs = sdkRes.takeLogs();
        success = sdkRes.isSuccess();
    }

    if (success)
    {
        TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);
        UtilityFunctions::moveInto(result.takeLogs(), exitLogs);
    }

    return { success, std::move(exitLogs) };
}

TaskResult ICamera::setParameter(
    const std::string& paramId,
    const std::string& categoryId,
    bool value)
{
    bool success = false;
    std::vector<Log> exitLogs;

    if (softwareParameters_->getParameter(paramId, categoryId))
    {
        TaskResult res = softwareParameters_->setParameter(paramId, categoryId, value);

        exitLogs = res.takeLogs();
        success = res.isSuccess();
    }
    else
    {
        TaskResult sdkRes = setBoolParameter(paramId, categoryId, value);

        exitLogs = sdkRes.takeLogs();
        success = sdkRes.isSuccess();
    }

    if (success)
    {
        TaskResult result = ParameterOwner::setParameter(paramId, categoryId, value);
        UtilityFunctions::moveInto(result.takeLogs(), exitLogs);
    }

    return { success, std::move(exitLogs) };
}

TaskResult ICamera::executeCommand(
    const std::string& paramId,
    const std::string& categoryId)
{
    bool success = false;
    std::vector<Log> exitLogs;

    if (softwareParameters_->getParameter(paramId, categoryId))
    {
        TaskResult res = softwareParameters_->executeCommand(paramId, categoryId);

        exitLogs = res.takeLogs();
        success = res.isSuccess();
    }
    else
    {
        TaskResult sdkRes = executeCommandSDK(paramId, categoryId);

        exitLogs = sdkRes.takeLogs();
        success = sdkRes.isSuccess();
    }

    if (success)
    {
        TaskResult result = ParameterOwner::executeCommand(paramId, categoryId);
        UtilityFunctions::moveInto(result.takeLogs(), exitLogs);
    }

    return { success, std::move(exitLogs) };
}

TaskResult ICamera::resetParameter(
    const std::string& paramId,
    const std::string& categoryId)
{
    std::shared_ptr<ParameterInfo> defaultParam = getDefaultParameter(paramId, categoryId);
    if (!defaultParam)
    {
        return { false, { "Parameter " + paramId + " in category " + categoryId + " does not exists in cache", Log::Level::ERR } };
    }

    TaskResult sdkRes;
    switch (defaultParam->dataType())
    {
    case DataType::INTEGER:
        return setParameter(paramId, categoryId, defaultParam->getValue<int>());

    case DataType::DOUBLE:
        return setParameter(paramId, categoryId, defaultParam->getValue<double>());

    case DataType::ENUMERATION:
        return setParameter(paramId, categoryId, defaultParam->getValue<int>());

    case DataType::BOOLEAN:
        return setParameter(paramId, categoryId, defaultParam->getValue<bool>());

    case DataType::STRING:
        return setParameter(paramId, categoryId, defaultParam->getValue<std::string>());

    default:
        break;
    }

    return { false, { "Parameter " + paramId + " in category " + categoryId + " has not resetable type", Log::Level::ERR } };
}

TaskResult ICamera::resetDirtyParameters()
{
    return TaskResult();
}

std::shared_ptr<ICameraInfo> ICamera::getCameraView() const
{
    return std::make_shared<ICameraInfoImpl>(std::static_pointer_cast<const ICamera>(shared_from_this()));
}

bool ICamera::isDetected() const
{
    std::shared_lock lock(stateMutex_);
    return stateMachine_.state().presence() == CameraState::Presence::DETECTED;
}

bool ICamera::isConnected() const
{
    std::shared_lock lock(stateMutex_);
    return stateMachine_.state().connection() == CameraState::Connection::CONNECTED;
}

bool ICamera::isGrabbing() const
{
    std::shared_lock lock(stateMutex_);
    return stateMachine_.state().activity() == CameraState::Activity::GRABBING;
}

bool ICamera::disconnectionRequested() const
{
    return disconnecting_.active();
}

void ICamera::setParametersPersistence(bool arePersistent)
{
    persistentParams_.store(arePersistent);
};

bool ICamera::areParametersPersistent() const
{
    return persistentParams_.load();
};

CameraState ICamera::state() const
{
    std::shared_lock lock(stateMutex_);
    return stateMachine_.state();
}

const std::string& ICamera::interfaceId() const
{
    return interfaceId_;
};

const std::string& ICamera::serial() const
{
    return serialNumber_;
};

CameraInterface ICamera::interfaceType() const
{
    return interfaceType_;
}

///////////////////////////////////////////////////////////////////////////////////////

void ICamera::loadSoftwareParameters(const std::vector<std::shared_ptr<ParameterInfo>>& params)
{
    softwareParameters_ = std::make_unique<SoftwareParameters>(params);

    addParameters(softwareParameters_->getFilteredParams());
}

///////////////////////////////////////////////////////////////////////////////////////

TaskResultP<CameraState> ICamera::doCheck()
{
    static constexpr size_t MAX_RETRIES = 5;
    static constexpr auto RETRY_DELAY = std::chrono::milliseconds(100);

    TaskResult result;
    for (size_t retry = 0; retry < MAX_RETRIES; ++retry)
    {
        if (isConnected())
        {
            result = checkConnectionHealth();
        }
        else
        {
            result = checkCamera();
        }

        if (result.isSuccess())
            break;

        std::this_thread::sleep_for(RETRY_DELAY);
    }

    std::vector<Log> exitLogs = result.takeLogs();

    if (result.isSuccess())
    {
        try
        {
            detectedState();
        }
        catch (const std::logic_error& ex)
        {
            exitLogs.push_back(
                { std::string("State transition error: ") + ex.what(), Log::Level::ERR }
            );
        }
    }
    else  // "Ci ho provato, ma non riesco a trovarla. Ferma tutto e diciamo che la camera non si trova più"
    {
        // We are ON the worker thread, which is also the thread running the grab loop:
        // the loop cannot make progress while we are here, so waiting for it would never end.
        // Finalize inline instead, while the camera is still CONNECTED
        // (CameraStateMachine::idle() throws otherwise). The doNextGrab task that may still
        // be queued sees !isGrabbing() and does nothing.
        if (isGrabbing())
        {
            requestStopGrabbing_.store(true);

            finalizeGrabLoop();

            if (isGrabbing())
            {
                exitLogs.push_back({ "Camera still marked as grabbing after finalization", Log::Level::ERR });
            }
        }

        if (isConnected())
        {
            // Never wait for a concurrent disconnect: if it is a queued task it runs after us
            // (doDisconnect is idempotent), if it is another thread it owns the flag.
            TaskResult disconnectRes = disconnectSync();

            UtilityFunctions::moveInto(disconnectRes.takeLogs(), exitLogs);
        }

        try
        {
            notDetectedState();
        }
        catch (const std::logic_error& ex)
        {
            exitLogs.push_back(
                { std::string("State transition error: ") + ex.what(), Log::Level::ERR }
            );
        }
    }


    return { state(), std::move(exitLogs) };
}

TaskResult ICamera::doConnect(std::optional<ActivityFlag::Scope> scope)
{
    // --- Step 1: Connecting ---
    TaskResult connectionResult = connectCamera();
    std::vector<Log> exitLogs = connectionResult.takeLogs();

    if (connectionResult.isSuccess())
    {
        try
        {
            connectedState();
        }
        catch (const std::logic_error& ex)
        {
            exitLogs.push_back(
                { std::string("State transition error: ") + ex.what(), Log::Level::ERR }
            );
        }

        // --- Step 2: Loading Params (only if connected successfully) ---
        clearAllParameters();

        TaskResultP<std::vector<std::shared_ptr<ParameterInfo>>> loadingParamsResult = loadCameraParams();
        UtilityFunctions::moveInto(loadingParamsResult.takeLogs(), exitLogs);

        std::vector<std::shared_ptr<ParameterInfo>> params = softwareParameters_->getFilteredParams();
        UtilityFunctions::moveInto(loadingParamsResult.takePayload(), params);

        initParameters(params);
    }
    else
    {
        // Connection failed, skip param loading
        exitLogs.push_back(
            { "Failed to connect to device", Log::Level::WARNING }
        );
    }

    return { connectionResult.isSuccess(), std::move(exitLogs) };
}

TaskResult ICamera::doDisconnect(std::optional<ActivityFlag::Scope> scope)
{
    // Task may have been queued before a grab started, or after someone else already disconnected.
    if (isGrabbing())
    {
        return { false, { "Cannot disconnect while grabbing", Log::Level::ERR } };
    }

    if (!isConnected())
    {
        return { true, { "Camera is not connected", Log::Level::INFO } };
    }

    std::vector<Log> exitLogs;

    if (!areParametersPersistent())
    {
        std::vector<ParamKey> local_editedParams = getDirtyParams();

        for (const auto& [paramId, categoryId] : local_editedParams)
        {
            TaskResult r = resetParameter(paramId, categoryId);

            UtilityFunctions::moveInto(r.takeLogs(), exitLogs);
        }
    }

    TaskResult result = disconnectCamera();
    UtilityFunctions::moveInto(result.takeLogs(), exitLogs);

    if (result.isSuccess())
    {
        try
        {
            disconnectedState();
        }
        catch (const std::logic_error& ex)
        {
            exitLogs.push_back(
                { std::string("State transition error: ") + ex.what(), Log::Level::ERR }
            );
        }
    }

    return { result.isSuccess(), exitLogs };
}

void ICamera::doTakeSnapshot(
    std::move_only_function<void(const TaskResultP<std::shared_ptr<const CvImage>>&)> func,
    int timeout)
{
    std::vector<Log> exitLogs;
    std::shared_ptr<const CvImage> snap;
    bool captureStarted = false;
    bool success = false;

    try
    {
        TaskResult setAcqModeRes = setAcquisitionMode(AcquisitionMode::SINGLE_FRAME);
        UtilityFunctions::moveInto(setAcqModeRes.takeLogs(), exitLogs);

        if (setAcqModeRes.isSuccess())
        {
            TaskResult startAcqRes = startFrameCapture();
            UtilityFunctions::moveInto(startAcqRes.takeLogs(), exitLogs);

            if (startAcqRes.isSuccess())
            {
                captureStarted = true;

                TaskResultP<std::shared_ptr<const CvImage>> acqResult = acquireFrame(timeout);
                UtilityFunctions::moveInto(acqResult.takeLogs(), exitLogs);

                if (acqResult.isSuccess())
                {
                    snap = acqResult.getPayload();
                    success = true;
                }
            }
        }
    }
    catch (const std::exception& ex)
    {
        exitLogs.push_back({ std::string("Exception while taking snapshot: ") + ex.what(), Log::Level::ERR });
    }
    catch (...)
    {
        exitLogs.push_back({ "Unknown exception while taking snapshot", Log::Level::ERR });
    }

    if (captureStarted)
    {
        try
        {
            TaskResult stopAcqRes = stopFrameCapture();
            UtilityFunctions::moveInto(stopAcqRes.takeLogs(), exitLogs);
        }
        catch (...)
        {
            exitLogs.push_back({ "Exception while stopping frame capture", Log::Level::ERR });
        }
    }

    // The caller is ALWAYS notified.
    try
    {
        if (success)
        {
            func({ snap, std::move(exitLogs) });
        }
        else
        {
            func({ std::nullopt, std::move(exitLogs) });
        }
    }
    catch (...)
    {
    }

    if (success)
    {
        addImageToBuffer(snap);
    }
}

void ICamera::scheduleNextGrab(
    int timeout,
    int consecutiveGrabFails)
{
    if (!requestStopGrabbing_.load())
    {
        worker_.enqueueTask(&ICamera::doNextGrab, this, timeout, consecutiveGrabFails);
    }
    else
    {
        finalizeGrabLoop();
    }
}

void ICamera::doNextGrab(
    int timeout,
    int consecutiveGrabFails)
{
    // The loop may already have been finalized from somewhere else (e.g. doCheck()).
    // Do NOT reschedule: this ends the chain.
    if (!isGrabbing())
    {
        return;
    }

    // Stop requested while this task was waiting in the queue: don't wait for one more frame.
    if (requestStopGrabbing_.load())
    {
        finalizeGrabLoop();
        return;
    }

    TaskResultP<std::shared_ptr<const CvImage>> acqResult;
    try
    {
        acqResult = acquireFrame(timeout);
    }
    catch (const std::exception& ex)
    {
        acqResult = TaskResultP<std::shared_ptr<const CvImage>>(std::nullopt, std::vector<Log>{ Log(ex.what(), Log::Level::ERR) });
    }
    catch (...)
    {
        acqResult = TaskResultP<std::shared_ptr<const CvImage>>(std::nullopt, std::vector<Log>{ Log("Unknown exception occurred", Log::Level::ERR) });
    }

    // Failure accounting is done first, so it cannot be skipped by an exception below
    const bool acquired = acqResult.isSuccess();
    bool giveUp = false;

    if (acquired)
    {
        consecutiveGrabFails = 0;
    }
    else if (++consecutiveGrabFails >= MAX_CONSECUTIVE_GRAB_FAILS)
    {
        giveUp = true;
        consecutiveGrabFails = 0;

        // Set the flag directly: stopGrab() can refuse (e.g. camera not connected anymore)
        // and its result was ignored, leaving the loop running forever.
        requestStopGrabbing_.store(true);
    }

    try
    {
        if (acquired)
        {
            addImageToBuffer(acqResult.getPayload());

            publish(MessageBody(
                MSG_ACQUIRED_FRAME,
                { { CAM_SERIAL, serial() } },
                acqResult.getLogs()
            ));
        }
        else
        {
            std::vector<Log> failLogs = acqResult.getLogs();

            if (giveUp)
            {
                failLogs.push_back({ "Stopping camera grabbing because 3 consecutive fails", Log::Level::ERR });
            }

            publish(MessageBody(
                MSG_ACQUIRED_FRAME_FAIL,
                { { CAM_SERIAL, serial() } },
                std::move(failLogs)
            ));
        }
    }
    catch (const std::exception& ex)
    {
        publish(MessageBody(
            MSG_ACQUIRED_FRAME_FAIL,
            { { CAM_SERIAL, serial() } },
            std::vector<Log>{ Log(ex.what(), Log::Level::ERR) }
        ));
    }
    catch (...)
    {
        publish(MessageBody(
            MSG_ACQUIRED_FRAME_FAIL,
            { { CAM_SERIAL, serial() } },
            std::vector<Log>{ Log("Unknown exception occurred", Log::Level::ERR) }
        ));
    }


    // Snapshots (each callback isolated: one throwing must not drop the others)

    std::deque<SnapshotRequest> pending;

    {
        std::lock_guard lock(snapshotRequestsMutex_);
        pending.swap(snapshotRequests_);
    }

    const auto now = std::chrono::steady_clock::now();

    for (auto& req : pending)
    {
        try
        {
            if (req.deadline < now)
            {
                std::vector<Log> exitLogs = acqResult.getLogs();

                exitLogs.push_back({ "Snapshot request timeout", Log::Level::ERR });

                req.func({ std::nullopt, std::move(exitLogs) });
            }
            else
            {
                req.func(acqResult);
            }
        }
        catch (...)
        {
        }
    }

    // Reschedules, or finalizes if a stop was requested in the meantime.
    scheduleNextGrab(timeout, consecutiveGrabFails);
}

void ICamera::finalizeGrabLoop()
{
    // Always runs on the worker thread (or, from shutdown(), after the worker is dead),
    // so it is serialized with the grab loop and with every other task.
    // Postcondition: the loop is dead, the stop flag is cleared and the state is IDLE
    // as long as the state machine allows it (idle() needs a CONNECTED camera).

    if (!isGrabbing())
    {
        requestStopGrabbing_.store(false);
        return;
    }

    MessageTaskScoped msg(MSG_STOP_GRABBING, msgDispatcher_, { { CAM_SERIAL, serial() } });
    msg.start();

    std::vector<Log> exitLogs;
    bool stopOk = true;

    try
    {
        TaskResult stopGrabResult = stopFrameCapture();

        stopOk = stopGrabResult.isSuccess();
        exitLogs = stopGrabResult.takeLogs();
    }
    catch (const std::exception& ex)
    {
        stopOk = false;
        exitLogs.push_back({ std::string("Exception while stopping frame capture: ") + ex.what(), Log::Level::ERR });
    }
    catch (...)
    {
        stopOk = false;
        exitLogs.push_back({ "Unknown exception while stopping frame capture", Log::Level::ERR });
    }

    try
    {
        idleState();
    }
    catch (const std::exception& ex)
    {
        exitLogs.push_back(
            { std::string("State transition error : ") + ex.what(), Log::Level::ERR }
        );
    }

    // Cleared AFTER the state change: nobody can observe "flag cleared but still GRABBING".
    requestStopGrabbing_.store(false);

    // Nobody will ever serve these any more.
    std::deque<SnapshotRequest> pending;
    {
        std::lock_guard lock(snapshotRequestsMutex_);
        pending.swap(snapshotRequests_);
    }
    for (auto& req : pending)
    {
        try
        {
            req.func({ std::nullopt, std::vector<Log>{ Log("Grabbing stopped before the snapshot could be served", Log::Level::ERR) } });
        }
        catch (...)
        {
        }
    }

    if (!stopOk)
    {
        exitLogs.push_back(
            { "Error while stopping underlying camera acquisition", Log::Level::WARNING }
        );
    }

    msg.complete(std::move(exitLogs));
}

TaskResult ICamera::waitStopGrab() const
{
    constexpr int maxWaitTimeMs = 20000; // 20 seconds timeout
    constexpr int checkIntervalMs = 100; // Check every 100ms
    int elapsedTimeMs = 0;

    while (isGrabbing() && elapsedTimeMs < maxWaitTimeMs)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(checkIntervalMs));
        elapsedTimeMs += checkIntervalMs;
    }

    if (!isGrabbing())
    {
        // Successfully stopped
        return true;
    }
    else
    {
        // Process didn't stop within the timeout period
        return { false, { "Failed to stop Image grabbing process (timeout " + std::to_string(maxWaitTimeMs / 1000) + "s).", Log::Level::ERR } };
    }
}

TaskResult ICamera::stopGrabSync()
{
    // BLOCKS until the grab loop (which lives on the worker) has finalized:
    // it must NEVER be called from the worker thread, or it can only time out.
    // (doCheck() calls finalizeGrabLoop() directly for that reason.)

    // A start may still be in flight: let it settle, otherwise the stop request is lost
    // (isGrabbing() is still false at that point).
    {
        const auto settleDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(20);
        while (startingGrab_.active() && std::chrono::steady_clock::now() < settleDeadline)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    if (!isGrabbing())
    {
        if (!isConnected())
        {
            return { false, { "Camera is not connected", Log::Level::ERR } };
        }

        return { true, { "Camera is not grabbing", Log::Level::INFO } };
    }

    // Idempotent: if another caller already asked, we simply wait for the same event
    requestStopGrabbing_.store(true);

    // The flag is NOT reset here, not even on timeout: only finalizeGrabLoop() clears it.
    // Clearing it on timeout would silently cancel a stop that was still pending.
    return waitStopGrab();
}

TaskResult ICamera::disconnectSync()
{
    if (isGrabbing())
    {
        return { false, { "Cannot disconnect while grabbing", Log::Level::ERR } };
    }

    if (!isConnected())
    {
        return { true, { "Camera is not connected", Log::Level::INFO } };
    }

    std::optional<ActivityFlag::Scope> scope = disconnecting_.tryScope();
    if (!scope)
    {
        // TODO: returning true is misleading

        return { true, { "Already trying to disconnect", Log::Level::INFO } };
    }


    MessageTaskScoped msg(MSG_DISCONNECT_CAMERA, msgDispatcher_, { { CAM_SERIAL, serial() } });

    msg.start();

    TaskResult res = doDisconnect();

    scope.reset();

    if (res.isSuccess())
    {
        msg.complete(res.takeLogs());
    }
    else
    {
        msg.abort(res.takeLogs());
    }

    return res;
}

void ICamera::addImageToBuffer(const std::shared_ptr<const CvImage>& newImage)
{
    std::unique_lock<std::shared_mutex> lock(bufferMutex_); // Acquire exclusive (write) lock

    imageBuffer_->push(newImage);
}

void ICamera::detectedState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.detected();
}

void ICamera::notDetectedState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.notDetected();
}

void ICamera::connectedState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.connected();
}

void ICamera::disconnectedState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.disconnected();
}

void ICamera::grabState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.grabbing();
}

void ICamera::idleState()
{
    std::unique_lock lock(stateMutex_);
    stateMachine_ = stateMachine_.idle();
}

std::shared_ptr<const ParameterOwner> ICamera::getSharedParameterOwner() const
{
    return std::static_pointer_cast<const ParameterOwner>(
        std::static_pointer_cast<const ICamera>(shared_from_this())
    );
}
