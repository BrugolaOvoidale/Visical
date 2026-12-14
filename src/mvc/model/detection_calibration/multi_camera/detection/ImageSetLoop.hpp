#pragma once
#include <queue>
#include <unordered_map>
#include <vector>
#include <logger/LogSink.hpp> 
#include "SetLoopContext.hpp"


/**
 * @brief File workflow: feeds one image per camera at a time to the detectors,
 * waits for all of them (FrameSetCollector), stores the resulting frame set, and
 * repeats until the images run out or a stop is requested.
 */
class ImageSetLoop : public LogSink
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit ImageSetLoop(
        SetLoopContext context,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~ImageSetLoop();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Checks that the images match the working rig.
     * @throws std::invalid_argument describing the first problem found.
     */
    static void validate(
        const std::unordered_map<std::string, std::vector<std::string>>& images,
        const std::vector<std::string>& rigCameraIds
    );

    /** @brief Queues the images and posts the loop. The session must already be 'starting'. */
    void begin(const std::unordered_map<std::string, std::vector<std::string>>& images);

    /** @brief Drops pending images. */
    void reset();

private:
    struct LoopState
    {
        std::optional<ActivityFlag::Scope> sessionOn;   // Shared so scheduled lambdas stay copyable
    };

    void startNextImages();

    void step(const std::shared_ptr<LoopState>& state);

    void scheduleNext(const std::shared_ptr<LoopState>& state);

    void finalize(LoopState& state);

private:
    SetLoopContext ctx_;

    std::unordered_map<std::string, std::queue<std::string>> queues_;
};
