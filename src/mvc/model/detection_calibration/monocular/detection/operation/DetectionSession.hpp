#pragma once
#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include <activity_flag/ActivityFlag.hpp>
#include "DetectionCommon.hpp"

/**
 * @brief Session state machine: type, flags and the current configuration snapshot.
 *
 * It owns *only* state and the start/stop handshake. It does not know about
 * cameras, images, results or messages.
 *
 *   idle --tryAcquireStart--> starting --markStarted--> running (ActivityFlag scope)
 *                                \--abortStart--> idle
 *   running --requestStop--> stopping --consumeStopRequest/clearStopRequest--> idle
 */
class DetectionSession
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    using Type = DetectionSessionType;

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionSession() = default;

    ~DetectionSession();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
    * @brief Tries to start handshake.
    * @returns NO_ERRORS if the caller now owns the start; ALREADY_ACTIVE otherwise.
    */
    TaskEnqueueResult tryAcquireStart();

    /** @brief True if a previous session exists and the new one cannot reuse its data. */
    bool requiresReset(
        Type newType,
        const std::string& cameraId
    ) const;

    void activate(
        Type type,
        std::shared_ptr<const DetectionSessionConfig> config
    );

    /** @brief The start request was fulfilled (the task is running). */
    void markStarted();

    /** @brief The start failed: releases the start AND stop requests. */
    void abortStart();

    /** @brief Back to NONE. Does not touch the request flags. */
    void reset();

    /**
    * @brief Tries to stop handshake.
    * @returns NO_ERRORS if the caller now owns the start; ALREADY_ACTIVE otherwise.
    */
    TaskEnqueueResult requestStop();

    bool stopRequested() const;

    /** @returns true if a stop was pending (and clears it). */
    bool consumeStopRequest();

    void clearStopRequest();

    /** @brief Marks the session as "running" for as long as the returned scope lives. */
    std::optional<ActivityFlag::Scope> beginActivity();

    bool isOn() const;

    bool isStarting() const;

    Type type() const;

    bool isLive() const;

    void setLive(bool live);

    std::shared_ptr<const DetectionSessionConfig> config() const;

    std::optional<std::string> cameraId() const;

    void updateIntrinsics(const CameraIntrinsics& intrinsics);

    void updatePattern(std::shared_ptr<const PatternParameters> pattern);

private:
    std::atomic<Type> type_{ Type::NONE };

    std::atomic<bool> live_{ false };

    std::atomic<bool> startRequested_{ false };

    std::atomic<bool> stopRequested_{ false };

    ActivityFlag activity_;

    mutable std::mutex configMutex_;
    std::shared_ptr<const DetectionSessionConfig> config_;
};
