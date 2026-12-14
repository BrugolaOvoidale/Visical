#pragma once
#include <mvc/model/detection_calibration/common/CalibrationStageModel.hpp>
#include <evaluator/Evaluator.hpp>
#include <cv/CvImage.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>
#include <shared_object/SharedObject.hpp>
#include <frame_set/FrameSynchronizer.hpp>
#include "DetectionModelMessages.hpp"
#include "DetectionMap.hpp"
#include "DetectionCommon.hpp"
#include "IDetectionEvents.hpp"


// Forward declarations
class CameraManager;
class PatternParameters;
class DetectionSession;
class DetectionRepository;
class LiveDetectionBuffer;
class SequenceEvaluationService;
class AutoCaptureService;
class ImagePreprocessor;
class DetectionPipelineFactory;
class BoardReprocessor;
class DetectionIngestor;
class CameraAcquisition;


/**
 * @brief Facade of the monocular detection step.
 *
 * This model coordinates these collaborators:
 *   DetectionSession            session state machine and config snapshot
 *   DetectionRepository         persistent results + original images
 *   LiveDetectionBuffer         volatile live results + pins
 *   SequenceEvaluationService   evaluation of the whole board set
 *   AutoCaptureService          "store it if it helps" policy
 *   ImagePreprocessor / DetectionPipeline(Factory) / DetectorFactory /
 *   PatternParametersBuilder    how ONE frame becomes an evaluated board
 *   BoardReprocessor            re-detect / re-evaluate everything
 *   DetectionIngestor           file / snapshot / synced-frame workflows
 *   CameraAcquisition           live loop, snapshots, camera sync/stop
 *
 * Requires 'std::shared_ptr' management.
 */
class DetectionModel : public CalibrationStageModel, public std::enable_shared_from_this<DetectionModel>
{
public:
    //-----------------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------------

    /** @brief Defines the source of the detection data. */
    using SessionType = DetectionSessionType;

    using ParameterOwner::setParameter;


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~DetectionModel();


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create and initialize a DetectionModel instance.
     *
     * Note that this class takes no responsibility on shutting down the CameraManager.
     *
     * @param cameraManager Pointer to the system camera controller.
     * @param rig Shared rig.
     * @param logger Optional logger for system messages.
     * @return A shared_ptr to the initialized model.
     * @throws If cameraManager or camIntrinsics are nullptr.
     */
    static std::shared_ptr<DetectionModel> create(
        const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<Logger>& logger = nullptr
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Gracefully stops session and clear the internal resources.
     */
    void shutdown() override;

    /**
     * @brief Initiates a background task to process a list of image files.
     * @param cameraId The camera serial number.
     * @param filePaths List of absolute paths to images.
     * @returns REJECTED if file paths is empty, NO_ERRORS otherwise.
     */
    TaskEnqueueResult startFileSession(
        const std::string& cameraId,
        const std::vector<std::string>& filePaths
    );

    /**
     * @brief Starts a live session from a specific camera.
     * @param cameraId The camera serial number.
     * @param snap If true, takes a single snapshot instead of a continuous stream.
     * @returns REJECTED if camera Id is empty, NO_ERRORS otherwise.
     */
    TaskEnqueueResult startCameraSession(
        const std::string& cameraId,
        bool snap = false
    );

    /**
     * @brief Starts a live session from a specific camera.
     * @param cameraId The camera serial number.
     * @returns REJECTED if camera Id is empty, NO_ERRORS otherwise.
     */
    TaskEnqueueResult startCameraSession(
        const std::string& cameraId,
        const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& frameSet
    );

    /**
     * @brief If true, detected boards during a Live session that passed all evaluation checks,
     * are automatically stored.
     */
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
    SessionType sessionType() const;

    /** @brief Returns the optional Id of the currently active camera. */
    std::optional<std::string> getWorkingCameraId() const;

    /** @brief Returns a shared interface of the detecions registry. */
    DetectionMap::Info detections() const;

    /** @brief Retrieves a temporary result from the live buffer. */
    std::optional<std::shared_ptr<DetectionResult>> getLiveDetectionResult(DetectionResult::Id id) const;

    /** @brief Returns the most recent result from the live stream. */
    std::shared_ptr<DetectionResult> getLatestLiveDetectionResult() const;

    /** @brief Returns a list of all boards that have been detected. See 'Board::isDetected'. */
    std::vector<std::shared_ptr<EvaluatedBoard>> getDetectedBoards() const;

    /** @brief Accesses the raw images associated with the detection results. */
    std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> getAllOriginalImages() const;

    /** @brief Gets the result of the latest sequence evaluation. */
    std::shared_ptr<EvaluatedBoardSequence> getEvaluatedSequence();

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<DetectionMap::Id> removeDetectionResults(DetectionMap::Id toRemoveId);

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<DetectionMap::Id> removeDetectionResults(DetectionResult::Id toRemoveId);

    /** @brief Clears all stored results and original images. */
    void removeAllDetectionsResults();

    /**
     * @brief Transfers a result from the volatile live buffer to the persistent registry.
     * @param frameId The Id of the live frame to promote.
     * @return The new Id in the persistent registry.
     */
    std::optional<DetectionMap::Id> promoteToSnapshot(DetectionResult::Id frameId);

    /**
     * @brief Pins a result of the volatile live buffer to prevent eviction until promoted or unpinned.
     * @param frameId The Id of the live frame to pin.
     * @return true if pinned, false otherwise.
     */
    bool pin(DetectionResult::Id frameId);

    /**
     * @brief Unpins a result of the volatile live buffer, free to be evicted.
     * @param frameId The Id of the live frame to unpin.
     */
    void unpin(DetectionResult::Id frameId);

    TaskResult setParameter(
        const std::string& paramId,
        const std::string& categoryId,
        int value
    ) override;

    TaskResult setParameter(
        const std::string& paramId,
        const std::string& categoryId,
        bool value
    ) override;

    TaskResult resetParameter(
        const std::string& paramId,
        const std::string& categoryId
    ) override;

    TaskResult resetDirtyParameters() override;

private:
    enum class IntrinsicsSource
    {
        RIG,                ///< Rig::camerasIntrinsics()
        CALIBRATED_CAMERA   ///< Rig::calibratedCameras()
    };

    class ModelEvents;      // IDetectionEvents -> message bus adapter

    // Private constructor used by the factories.
    DetectionModel(
        const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    // Initializes internal resources.
    void init(const std::shared_ptr<CameraManager>& cameraManager);

    // Create the parameters of this domain
    void createDomainParameters();

    std::optional<CameraIntrinsics> resolveIntrinsics(
        const std::string& cameraId,
        IntrinsicsSource source
    ) const;

    TaskEnqueueResult beginSession(
        DetectionSessionType type,
        const std::string& cameraId,
        IntrinsicsSource source
    );

    // Clears current session-related resources.
    void clearSession();

    void subscribeToSharedObjects();

    void unsubscribeFromSharedObjects();

    TaskResultP<std::shared_ptr<PatternParameters>> makeDetectionParameters() const;

    // Enqueue a board detection from a snapshot captured frame task.
    TaskEnqueueResult findBoardFromSnapTask(const std::shared_ptr<const CvImage>& image);

    // Implementation of the board detection from image files on disk.
    TaskResult doFindBoardFromImages(const std::vector<std::string>& filePaths);

    // Implementation of board detection from a captured frame.
    TaskResult doFindBoardFromSnap(const std::shared_ptr<const CvImage>& originalImage);

    // Implementation of board detection from a captured synced frame.
    TaskResult doFindBoardSyncedLive(const std::shared_ptr<FrameSet<SyncedFrameSetMetadata>>& originalImage);

    // Implementation of re-detection logic.
    TaskResult doRerunAllBoards();

    // Implementation of re-evaluation all logic.
    TaskResult doReEvaluateAllBoards();

    // Implementation of re-evaluation all logic, with specific plugin.
    TaskResult doReEvaluateAllBoardsSingleCheck(const std::string& pluginId);

    template <typename MsgId, typename Task, typename... Args>
    TaskEnqueueResult enqueueReprocessing(
        const MsgId& message,
        Task task,
        Args&&... args
    );

    // Enqueue a re-detection of all stored boards task.
    TaskEnqueueResult rerunAllBoards();

    // Enqueue a re-evaluation of all stored boards task.
    TaskEnqueueResult reEvaluateAllEntries() override;

    // Enqueue a re-evaluation of all stored boards task, specifying which plugin.
    TaskEnqueueResult reEvaluateAllEntries(const std::string& pluginId) override;

    // Enqueue a re-evaluation of all stored boards sequence task.
    TaskEnqueueResult reEvaluateSequence() override;

    // Implementation of re-evaluation sequence logic, with specific plugin.
    TaskEnqueueResult reEvaluateSequence(const std::string& pluginId) override;

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getEntryPluginsFactory() const override;

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getSequencePluginsFactory() const override;

    std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    void rigChanged();

    void onRigChanged(const Message& message);

    void boardGeometryChanged();

    void onBoardGeometryChanged(const Message& message);


private:
    // Shared rig.
    SharedObject<Rig> rig_;

    // Shared board geometry.
    SharedObject<BoardGeometryConfiguration> boardGeometry_;

    bool subscribedToSharedObjects_{ false };

    // Evaluator for single board evaluation.
    std::shared_ptr<Evaluator<std::shared_ptr<Board>>> boardEval_;

    // Evaluator for sequence of boards evaluation.
    std::shared_ptr<Evaluator<std::vector<std::shared_ptr<Board>>>> boardSeqEval_;

    std::shared_ptr<IDetectionEvents> events_;

    std::shared_ptr<DetectionSession> session_;

    std::shared_ptr<DetectionRepository> repository_;

    std::shared_ptr<LiveDetectionBuffer> liveBuffer_;

    std::shared_ptr<SequenceEvaluationService> sequence_;

    std::shared_ptr<AutoCaptureService> autoCapture_;

    std::shared_ptr<ImagePreprocessor> preprocessor_;

    std::shared_ptr<DetectionPipelineFactory> pipelines_;

    std::unique_ptr<BoardReprocessor> reprocessor_;

    std::unique_ptr<DetectionIngestor> ingestor_;

    std::unique_ptr<CameraAcquisition> camera_;
};
