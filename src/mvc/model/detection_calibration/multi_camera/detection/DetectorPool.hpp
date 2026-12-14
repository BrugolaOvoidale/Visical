#pragma once
#include <functional>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>

/**
 * @brief The per-camera monocular detectors of the rig, and every lookup on them.
 *
 * Thread-safe: the pool is rebuilt on the worker when the rig changes, while the
 * UI may query it. Lookups return shared_ptr copies, so a rebuild never leaves
 * a caller with a dangling model.
 */
class DetectorPool
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    /** @brief Creates one fully configured and wired detector. */
    using Factory = std::function<std::shared_ptr<DetectionModel>()>;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit DetectorPool(Factory factory);

    ~DetectorPool();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Discards the current detectors and creates one per camera. */
    void rebuild(const std::vector<std::string>& cameraIds);

    /** @brief True if the pool has exactly these cameras (no more, no less). */
    bool matches(const std::vector<std::string>& cameraIds) const;

    /** @returns nullptr if the camera is unknown. */
    std::shared_ptr<DetectionModel> get(const std::string& cameraId) const;

    /** @returns nullptr if the camera is unknown. */
    std::shared_ptr<DetectionModel> getBySource(SourceId sourceId) const;

    /** @returns std::nullopt if the camera is unknown. */
    std::optional<std::string> cameraIdOf(SourceId sourceId) const;

    std::vector<std::string> cameraIds() const;

    std::vector<std::shared_ptr<DetectionModel>> all() const;

    size_t size() const;

    /** @brief Asks every detector to stop. */
    void stopAll();

    /** @brief Ends the session of every detector. */
    void endAll();

private:
    Factory factory_;

    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, std::shared_ptr<DetectionModel>> models_;
};
