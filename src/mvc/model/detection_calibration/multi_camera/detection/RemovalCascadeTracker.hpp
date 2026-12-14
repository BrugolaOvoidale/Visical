#pragma once
#include <memory>
#include <mutex>
#include <string>
#include <vector>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionCommon.hpp>

// Forward declarations
template <typename T> class HitTracker;


/**
 * @brief De-duplicates the echo of a removal started by this model.
 *
 * When a frame set is removed, every camera's detector removes its own result and
 * each one reports it back. The model only needs to react ONCE, after all the
 * expected cameras have reported. begin() declares who is expected; shouldHandle()
 * returns true only for the event that completes the group (and for events that
 * were not triggered by a cascade, e.g. the user removing a board in a detector).
 */
class RemovalCascadeTracker : public MessageLogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    RemovalCascadeTracker(const std::shared_ptr<Logger>& logger = nullptr);

    ~RemovalCascadeTracker();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Starts (or extends) a cascade that expects one event from each of these cameras. */
    void begin(std::vector<std::string> expectedCameraIds);

    /** @returns true if the model must handle this removal event. */
    bool shouldHandle(const std::string& cameraId);

private:
    MessageLogSink log_;

    std::mutex mutex_;
    std::unique_ptr<HitTracker<std::string>> tracker_;
};
