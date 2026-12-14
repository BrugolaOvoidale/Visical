#pragma once
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>


// Forward declarations
class DetectionResult;


/**
 * @brief Join barrier: one slot per camera, filled when that camera's detector
 * has produced its result for the current frame set.
 *
 *   empty slot       -> result not arrived yet
 *   slot == nullptr  -> the detector failed (the frame set is built without it)
 *
 * Not thread-safe by design: it is only touched from the model's worker.
 */
class FrameSetCollector
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    FrameSetCollector() = default;

    ~FrameSetCollector();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief New set of cameras; all slots empty. */
    void reset(const std::vector<std::string>& cameraIds);

    /** @brief Empties every slot (keeps the cameras). */
    void clear();

    /** @returns false if the camera is unknown. */
    bool fill(
        const std::string& cameraId,
        std::shared_ptr<DetectionResult> result
    );

    /** @returns true only if the camera is known and its slot was empty. */
    bool fillIfEmpty(
        const std::string& cameraId,
        std::shared_ptr<DetectionResult> result
    );

    bool allFilled() const;

    bool anyFilled() const;

    /** @brief Takes the arrived results (failed ones are skipped) and empties the slots. */
    std::unordered_map<std::string, std::shared_ptr<DetectionResult>> drain();

private:
    std::unordered_map<std::string, std::optional<std::shared_ptr<DetectionResult>>> slots_;
};
