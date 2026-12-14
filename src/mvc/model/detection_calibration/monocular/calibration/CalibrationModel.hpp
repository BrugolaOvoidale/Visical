#pragma once
#include <unordered_set>
#include <evaluator/Evaluator.hpp>
#include <cv/CvImage.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <calibration/calibrator/CalibrationParameters.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <activity_flag/ActivityFlag.hpp>
#include <shared_object/SharedObject.hpp>
#include "CalibrationModelMessages.hpp"
#include "BoardMap.hpp"
#include "../../common/CalibrationStageModel.hpp"


/**
 * @brief The central engine for camera calibration and its evaluation.
 *
 * This class manages the calibration process, performing camera calibration,
 * and providing interfaces for undistorting images and retrieving calibration results.
 * It integrates with evaluators for both individual calibrated boards and calibrated
 * camera model, allowing for comprehensive evaluation and feedback during the calibration
 * process.
 * The model also manages parameters related to calibration and provides mechanisms for
 * logging messages throughout the process.
 */
class CalibrationModel :    public CalibrationStageModel,
                            public std::enable_shared_from_this<CalibrationModel>
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~CalibrationModel() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create and initialize a CalibrationModel instance.
     * @param rig Shared camera rig.
     * @param logger Optional logger for system messages.
     * @return A shared_ptr to the initialized model.
     */
    static std::shared_ptr<CalibrationModel> create(
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Replaces the current working dataset with a new set of boards.
     * @param boards Vector of shared pointers to Board objects.
     */
    bool setDataset(
        const std::vector<std::shared_ptr<Board>>& boards,
        const std::string& tag = Rig::DUMMY_TAG
    );

    /**
     * @brief Mark this board if is usable during calibration.
     * @param id Identifier of the Board object.
     * @param include If this board should be included.
     * @return true if dataset has said board, false otherwise.
     */
    bool includeBoard(
        BoardMap::Id id,
        bool include = true
    );

    /**
     * @brief Mark this board as not usable during calibration.
     * @param id Identifier of the Board object.
     * @return true if dataset has said board, false otherwise.
     */
    bool excludeBoard(BoardMap::Id id);

    /**
     * @brief Mark all sets to usable during calibration.
     */
    void includeAllBoards(bool include = true);

    /**
     * @brief Mark problematic sets to usable during calibration.
     * @param include If problematic sets should be included.
     */
    void includeProblematic(bool include = true);

    /**
     * @brief Invert current set exclusion.
     */
    void invertBoardInclusion();

    /** * @brief Return the Ids set of the excluded boards. */
    std::unordered_set<BoardMap::Id> excludedBoardsIds() const;

    /**
     * @brief High-level command to trigger the camera calibration process.
     * @return REJECTED if working dataset is empty, NO_ERRORS otherwise.
     */
    TaskEnqueueResult calibrateCamera();

    /**
     * @brief Undistorts an image using the current calibration parameters.
     * @param image The input image.
     * @return A task result containing the undistorted CvImage.
     */
    TaskResultP<CvImage> undistort(const CvImage& image) const;

    /** @brief Retrieves a board using the Map-specific Id. */
    std::optional<std::shared_ptr<Board>> getBoard(BoardMap::Id id) const;

    /** @brief Returns the current dataset. */
    std::map<BoardMap::Id, std::shared_ptr<Board>> getWorkingDataset() const;

    /** @brief Returns the current dataset, without excluded boards. */
    std::map<BoardMap::Id, std::shared_ptr<Board>> getUsableDataset() const;

    /** @brief Returns the current dataset tag. */
    std::string getWorkingDatasetTag() const;

    /** @brief Returns the total number of boards in the current dataset. */
    size_t countBoards() const;

    /**
     * @brief Removes a specific board.
     * @return The Id of the next available board. See 'ObjectRegistry::remove'.
     */
    std::optional<BoardMap::Id> removeBoard(BoardMap::Id toRemoveId);

    /** @brief Returns the result of the most recent successful calibration run. */
    std::optional<CalibrationResult> getLastCalibrationResult() const;

private:
    // Private constructor used by the factories.
    CalibrationModel(
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    // Initializes internal resources.
    void init();

    // The calibration task.
    TaskResultP<CalibrationResult> calibrateCameraTask();

    // The actual worker function executed on a background thread for calibration.
    TaskResultP<CalibrationResult> calibrateCameraOnce();

    // Enqueue a re-evaluation of all stored boards task.
    TaskEnqueueResult reEvaluateAllEntries() override;

    // Enqueue a re-evaluation of all stored boards task, specifying which plugin.
    TaskEnqueueResult reEvaluateAllEntries(const std::string& pluginId) override;

    // Enqueue a re-evaluation of all stored boards sequence task.
    TaskEnqueueResult reEvaluateSequence() override;

    // Implementation of re-evaluation sequence logic, with specific plugin.
    TaskEnqueueResult reEvaluateSequence(const std::string& pluginId) override;

    // Implementation of re-evaluation all logic.
    void doReEvaluateAllBoards();

    // Implementation of re-evaluation all logic, with specific plugin.
    void doReEvaluateAllBoardsSingleCheck(const std::string& id);

    // Implementation of re-evaluation sequence logic.
    void doReEvaluateSequence();

    // Enqueue a re-evaluation of all stored boards sequence task, specifying which plugin.
    void doReEvaluateSequenceSingleCheck(const std::string& id);

    // Checks if current parameter values are valid.
    void createDomainParameters();

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getEntryPluginsFactory() const override;

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getSequencePluginsFactory() const override;

    void validateCalibrationParameters();

    std::optional<CalibrationParameters> getCalibrationParameters();

    std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

    void onCamIntrinsicsChanged(const Message& msg);

private:
    // Shared camera intrinsics.
    SharedObject<Rig> rig_;

    // Protects session related stuff.
    mutable std::shared_mutex workingDatasetMutex_;

    // Control flag to indicate if a calibration task is currently running.
    ActivityFlag calibration_;

    // Control flag for the re-run calibration request
    std::atomic<bool> rerunRequested_{ false };

    // The collection of boards currently being processed.
    BoardMap workingDataset_;

    //
    std::string workingDatasetTag_;

    //
    std::unordered_set<BoardMap::Id> excludedBoards_;

    // Protects lastCalibResult_.
    mutable std::shared_mutex lastCalibResultMutex_;
    std::optional<CalibrationResult> lastCalibResult_;

    // Cache of the last calibration output.
    std::shared_ptr<Evaluator<CalibratedBoard>> boardEval_;

    // Evaluates individual board quality.
    std::shared_ptr<Evaluator<CalibratedCamera>> boardSeqEval_;
};
