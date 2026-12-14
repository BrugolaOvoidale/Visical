#pragma once
#include <atomic>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/common/CalibrationStageModel.hpp>
#include <frame_set/FrameSynchronizer.hpp>
#include <frame_set/FrameSet.hpp>
#include "frame_set_sequence/EvaluatedFrameSetSequence.hpp"
#include "frame_set_sequence/plugins/FrameSetSequencePlugin.hpp"
#include "EvaluatedFrameSetMap.hpp"
#include "DetectionFrameSetResult.hpp"
#include "DetectionModelProxy.hpp"
#include "IMultiCameraEvents.hpp"


// Forward declarations
class CvImage;
class CameraManager;
class DetectionSession;
class CurrentFrameSet;
class FrameSetCollector;
class FrameSetAssembler;
class FrameSetRepository;
class FrameSetSequenceService;
class FrameSetReevaluator;
class FrameSetReconciler;
class DetectorPool;
class RemovalCascadeTracker;
class LiveFrameSetBuffer;
class ImageSetLoop;
class LiveSetLoop;


/**
 * @brief Facade of the multi-camera detection step.
 *
 * This model coordinates these collaborators:
 *   DetectionSession           (shared with the monocular step) start/stop state machine
 *   DetectorPool               the per-camera detectors and their lookups
 *   FrameSetCollector          join barrier: waits for every camera's result
 *   FrameSetAssembler          metadata + per-camera results -> evaluated frame set
 *   FrameSetRepository         persistent frame sets
 *   LiveFrameSetBuffer         volatile live frame sets
 *   FrameSetSequenceService    evaluation of the whole frame-set list
 *   FrameSetReevaluator        re-evaluation of every stored frame set
 *   FrameSetReconciler         keeps frame sets in sync with monocular changes
 *   RemovalCascadeTracker      reacts once to the echo of a removal started here
 *   ImageSetLoop / LiveSetLoop the two acquisition workflows
 *
 * Requires 'std::shared_ptr' management.
 */
class MultiCameraDetectionModel : public CalibrationStageModel, public std::enable_shared_from_this<MultiCameraDetectionModel>
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Create and initialize a MultiCameraDetectionModel instance.
     *
     * Note that this class takes no responsibility on shutting down the CameraManager.
     *
     * @param cameraManager Pointer to the system camera controller.
     * @param rig List of cameras in the rig.
     * @param boardGeometry Shared camera board geometry.
     * @param logger Optional logger for system messages.
     * @throws If cameraManager is nullptr.
     */
    MultiCameraDetectionModel(
        const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionModel();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Gracefully stops session and clear the internal resources. */
    void shutdown() override;

    /**
     * @brief Initiates a background task to process a list of image files.
     * @param rig Cameras with their absolute paths to images.
     * @returns REJECTED if rig is malformed (see 'validateCameraImagesRig'), NO_ERRORS otherwise.
     */
    TaskEnqueueResult startFileSession(std::unordered_map<std::string, std::vector<std::string>> rig);

    /**
     * @brief Starts a live session.
     * @param snap If true, takes a single snapshot instead of a continuous stream.
     * @returns NO_ERRORS otherwise.
     */
    TaskEnqueueResult startCameraSession(bool snap = false);

    /** @throws std::invalid_argument if the images do not match the working rig. */
    void validateCameraImagesRig(const std::unordered_map<std::string, std::vector<std::string>>& rig) const;

    /** @brief If true, live frame sets that pass all evaluation checks are automatically stored. */
    void setAutoCapture(bool enabled);

    /** @brief Returns true if Auto Capture feature is enabled. */
    bool getAutoCapture() const;

    /**
     * @brief Requests the termination of the current session.
     * @returns ALREADY_DONE if session is not running, ALREADY_ACTIVE if a stop request is in progress, NO_ERRORS otherwise.
     */
    TaskEnqueueResult stopSession();

    void endSession();

    /** @brief Returns true if a session is on. */
    bool isSessionOn() const;

    /** @brief Returns true if the current CAMERA session is from a camera live stream. */
    bool isLiveSession() const;

    /** @brief Returns true if a session is starting. */
    bool isStartingSession() const;

    /** @brief Returns the current session type. */
    DetectionModel::SessionType sessionType() const;

    /** @brief Returns the currently active Rig. */
    Rig getRig() const;

    /** @brief Returns a shared interface of the detecions registry. */
    EvaluatedFrameSetMap::Info detections() const;

    /** @brief Retrieves a temporary result from the live buffer. */
    std::optional<std::shared_ptr<EvaluatedFrameSet>> getLiveDetectionResult(SyncedFrameSetMetadata::Id id) const;

    /** @brief Returns the most recent result from the live stream. */
    std::optional<std::shared_ptr<EvaluatedFrameSet>> getLatestLiveDetectionResult() const;

    /** @brief Gets the result of the latest sequence evaluation. */
    std::shared_ptr<EvaluatedFrameSetSequence> getEvaluatedSequence();

    /** @brief Find frame set Id from a monocular detection id. */
    std::optional<FrameSetMetadata::Id> findFrameSetId(
        const std::string& cameraId,
        DetectionResult::Id toFindId
    ) const;

    /** @brief Find frame set Id from a monocular map id. */
    std::optional<FrameSetMetadata::Id> findFrameSetId(
        const std::string& cameraId,
        DetectionMap::Id toFindId
    ) const;

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<EvaluatedFrameSetMap::Id> removeDetectionResults(EvaluatedFrameSetMap::Id toRemoveId);

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<EvaluatedFrameSetMap::Id> removeDetectionResults(FrameSetMetadata::Id toRemoveId);

    /** @brief Clears all stored results and original images. */
    void removeAllDetectionsResults();

    /**
     * @brief Transfers a result from the volatile live buffer to the persistent registry.
     * @param frameSetId The Id of the live frame-set to promote.
     * @return The new Id in the persistent registry.
     */
    std::optional<EvaluatedFrameSetMap::Id> promoteToSnapshot(SyncedFrameSetMetadata::Id frameSetId);

    /** @brief Gets the detector for this camera. */
    std::optional<DetectionModelProxy> getDetector(const std::string& cameraId) const;

    /** @brief Gets all the detectors. */
    std::vector<DetectionModelProxy> getAllDetectors() const;

    /** @brief Set the default detector plugins per-entry. */
    void setDefaultDetectorEntryPlugins(std::vector<DatasetEvaluationEngine::PluginDTO> plugins);

    /** @brief Set the default detector plugins per-sequence. */
    void setDefaultDetectorSequencePlugins(std::vector<DatasetEvaluationEngine::PluginDTO> plugins);

    /** @brief Get the default detector plugins per-entry. */
    std::vector<DatasetEvaluationEngine::PluginDTO> getDefaultDetectorEntryPlugins();

    /** @brief Get the default detector plugins per-sequence. */
    std::vector<DatasetEvaluationEngine::PluginDTO> getDefaultDetectorSequencePlugins();

private:
    class ModelEvents;

    // Initializes internal resources.
    void init();

    // Create the parameters of this domain
    void createDomainParameters();

    std::shared_ptr<DetectionModel> createDetector();

    void rebuildDetectors(const std::vector<std::string>& cameraIds);

    void clearSession();

    void unpinEvicted(const std::vector<std::shared_ptr<EvaluatedFrameSet>>& evicted);

    // Enqueue a re-evaluation of all stored boards task.
    TaskEnqueueResult reEvaluateAllEntries() override;

    // Enqueue a re-evaluation of all stored boards task, specifying which plugin.
    TaskEnqueueResult reEvaluateAllEntries(const std::string& pluginId) override;

    // Enqueue a re-evaluation of all stored boards sequence task.
    TaskEnqueueResult reEvaluateSequence() override;

    // Implementation of re-evaluation sequence logic, with specific plugin.
    TaskEnqueueResult reEvaluateSequence(const std::string& pluginId) override;

    template <typename Task, typename... Args>
    TaskEnqueueResult enqueueReevaluation(Task task, Args&&... args);

    TaskResult doReEvaluateAllEntries();

    TaskResult doReEvaluateAllEntriesSingleCheck(const std::string& pluginId);

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getEntryPluginsFactory() const override;

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getSequencePluginsFactory() const override;

    std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    void boardFromImages(const MessageTask& message);
    void onBoardFromImages(const MessageTask& message);

    void boardFromLive(const MessageTask& message);
    void onBoardFromLive(const MessageTask& message);

    void storedLiveBoard(const MessageP<std::shared_ptr<DetectionResult>>& message);
    void onStoredLiveBoard(const MessageP<std::shared_ptr<DetectionResult>>& message);

    TaskResult boardUpdate(const MessageP<DetectionMap::Entry>& message);
    void onBoardUpdate(const MessageP<DetectionMap::Entry>& message);

    TaskResult boardRemoved(const MessageP<DetectionMap::Entry>& message);
    void onBoardRemoved(const MessageP<DetectionMap::Entry>& message);

    TaskResult allBoardsRemoved(const Message& message);
    void onAllBoardsRemoved(const Message& message);

    void rigChanged();
    void onRigChanged(const Message& message);

private:
    std::shared_ptr<CameraManager> cameraManager_;
    SharedObject<Rig> rig_;

    SharedObject<BoardGeometryConfiguration> boardGeometry_;

    std::atomic<bool> autoCapture_{ false };

    std::vector<DatasetEvaluationEngine::PluginDTO> defaultDetectorEntryPlugins_;

    std::vector<DatasetEvaluationEngine::PluginDTO> defaultDetectorSequencePlugins_;

    std::shared_ptr<Evaluator<std::shared_ptr<DetectionFrameSetResult>>> frameSetEval_;

    std::shared_ptr<Evaluator<RigSequence>> frameSetSeqEval_;

    std::shared_ptr<IMultiCameraEvents> events_;

    std::shared_ptr<DetectionSession> session_;

    std::shared_ptr<CurrentFrameSet> currentFrameSet_;

    std::shared_ptr<FrameSetCollector> collector_;

    std::shared_ptr<FrameSetAssembler> assembler_;

    std::shared_ptr<FrameSetRepository> repository_;

    std::shared_ptr<FrameSetSequenceService> sequence_;

    std::unique_ptr<FrameSetReevaluator> reevaluator_;

    std::shared_ptr<DetectorPool> detectors_;

    std::unique_ptr<RemovalCascadeTracker> cascade_;

    std::unique_ptr<FrameSetReconciler> reconciler_;

    std::shared_ptr<LiveFrameSetBuffer> liveBuffer_;

    std::unique_ptr<ImageSetLoop> imageLoop_;

    std::unique_ptr<LiveSetLoop> liveLoop_;
};
