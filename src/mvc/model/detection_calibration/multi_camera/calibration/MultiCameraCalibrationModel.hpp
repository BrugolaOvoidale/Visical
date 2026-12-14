#pragma once
#include <evaluator/Evaluator.hpp>
#include <calibration/calibrator/CalibratedRig.hpp>
#include <calibration/calibrator/MultiCameraCalibrationParameters.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <frame_set/FrameSet.hpp>
#include <shared_object/SharedObject.hpp>
#include <activity_flag/ActivityFlag.hpp>
#include "MultiCameraCalibrationModelMessages.hpp"
#include "FrameSetMap.hpp"
#include "calibrated_frame_set/EvaluatedCalibratedFrameSet.hpp"
#include "calibrated_rig/plugins/CalibratedRigPlugin.hpp"
#include "../../common/CalibrationStageModel.hpp"


/**
 * @brief The central engine for set calibration and evaluation.
 *
 * This class manages the calibration process, performing rig calibration,
 * and providing interfaces for undistorting images and retrieving calibration results.
 * It integrates with evaluators for both individual calibrated frame-sets and calibrated
 * camera model, allowing for comprehensive evaluation and feedback during the calibration
 * process.
 * The model also manages parameters related to calibration and provides mechanisms for
 * logging messages throughout the process.
 */
class MultiCameraCalibrationModel : public CalibrationStageModel,
                                    public std::enable_shared_from_this<MultiCameraCalibrationModel>
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    ~MultiCameraCalibrationModel() = default;


    //-----------------------------------------------------------------------------
    // Construction from factories
    //-----------------------------------------------------------------------------

    /**
     * @brief Factory method to create and initialize a MultiCameraCalibrationModel instance.
     * @param rig Shared camera rig.
     * @param logger Optional logger for system messages.
     * @return A shared_ptr to the initialized model.
     */
    static std::shared_ptr<MultiCameraCalibrationModel> create(
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    SharedObject<Rig> sharedRig() const;

    /**
     * @brief Replaces the current working dataset with a new set.
     * @param sets sets map for each set and camera.
     */
    bool setDataset(const std::vector<std::shared_ptr<DetectionFrameSetResult>>& sets);

    /**
     * @brief Mark this set if is usable during calibration.
     * @param id Identifier of the FrameSet object.
     * @param include If this set should be included.
     * @return true if dataset has said set, false otherwise.
     */
    bool includeSet(
        FrameSetMap::Id id,
        bool include = true
    );

    /**
     * @brief Mark all sets to usable during calibration.
     */
    void includeAllSets(bool include = true);

    /**
     * @brief Mark problematic sets to usable during calibration.
     * @param include If problematic sets should be included.
     */
    void includeProblematic(bool include = true);

    /**
     * @brief Invert current set exclusion.
     */
    void invertSetInclusion();

    /** * @brief Return the Ids set of the excluded sets. */
    std::unordered_set<FrameSetMap::Id> excludedSetsIds() const;

    /**
     * @brief High-level command to trigger the rig calibration process.
     * @return REJECTED if working dataset is empty, NO_ERRORS otherwise.
     */
    TaskEnqueueResult calibrateRig();

    /** @brief Retrieves a board using the Map-specific Id. */
    std::optional<std::shared_ptr<DetectionFrameSetResult>> getSet(FrameSetMap::Id id) const;

    /** @brief Returns the current dataset. */
    std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> getWorkingDataset() const;

    /** @brief Returns the current dataset, without excluded sets. */
    std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>> getUsableDataset() const;

    /** @brief Returns the total number of sets in the current dataset. */
    size_t countSets() const;

    /**
     * @brief Removes a specific set.
     * @return The Id of the next available board. See 'ObjectRegistry::remove'.
     */
    std::optional<FrameSetMap::Id> removeSet(FrameSetMap::Id toRemoveId);

    /** @brief Returns the result of the most recent successful calibration run. */
    std::optional<MultiCameraCalibrationResult> getLastCalibrationResult() const;

private:
    // Private constructor used by the factories.
    MultiCameraCalibrationModel(
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    // Initializes internal resources.
    void init();

    // The calibration task.
    TaskResultP<MultiCameraCalibrationResult> calibrateRigTask();

    // The actual worker function executed on a background thread for calibration.
    TaskResultP<MultiCameraCalibrationResult> calibrateRigOnce();

    // Enqueue a re-evaluation of all stored frame-sets task.
    TaskEnqueueResult reEvaluateAllEntries() override;

    // Enqueue a re-evaluation of all stored frame-sets task, specifying which plugin.
    TaskEnqueueResult reEvaluateAllEntries(const std::string& pluginId) override;

    // Enqueue a re-evaluation of all stored frame-sets sequence task.
    TaskEnqueueResult reEvaluateSequence() override;

    // Implementation of re-evaluation sequence logic, with specific plugin.
    TaskEnqueueResult reEvaluateSequence(const std::string& pluginId) override;

    // Implementation of re-evaluation all logic.
    void doReEvaluateAllEntries();

    // Implementation of re-evaluation all logic, with specific plugin.
    void doReEvaluateAllEntriesSingleCheck(const std::string& pluginId);

    // Implementation of re-evaluation sequence logic.
    void doReEvaluateSequence();

    // Enqueue a re-evaluation of all stored frame-sets sequence task, specifying which plugin.
    void doReEvaluateSequenceSingleCheck(const std::string& pluginId);

    // 
    void createDomainParameters();

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getEntryPluginsFactory() const override;

    const std::unordered_map<std::string_view, std::function<std::shared_ptr<PluginContext>()>>& getSequencePluginsFactory() const override;

    std::optional<MultiCameraCalibrationParameters> getCalibrationParameters();

    std::shared_ptr<const ParameterOwner> getSharedParameterOwner() const override;

private:
    // Shared camera intrinsics.
    SharedObject<Rig> rig_;

    // Protects session related stuff.
    mutable std::shared_mutex workingDatasetMutex_;

    // Control flag to indicate if a calibration task is currently running.
    ActivityFlag calibration_;

    // Control flag for the re-run calibration request
    std::atomic<bool> rerunRequested_{ false };

    // The collection of frame-sets currently being processed.
    FrameSetMap workingDataset_;

    //
    std::unordered_set<FrameSetMap::Id> excludedSets_;

    // Protects lastCalibResult_.
    mutable std::shared_mutex lastCalibResultMutex_;
    std::optional<MultiCameraCalibrationResult> lastCalibResult_;

    // Evaluates individual entry quality.
    std::shared_ptr<Evaluator<CalibratedFrameSet>> entryEval_;

    // Evaluates whole sequence quality.
    std::shared_ptr<Evaluator<CalibratedRigSequence>> sequenceEval_;
};
