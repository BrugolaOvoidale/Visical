#pragma once
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionModel.hpp>
#include <mvc/model/detection_calibration/DatasetEvaluationEngineProxy.hpp>
#include <parameter/ParameterOwnerProxy.hpp>


/**
 * @brief The central engine for board detection and evaluation.
 *
 * This class coordinates camera/file streams, image processing, and board evaluation logic.
 * It operates asynchronously by inheriting from AsyncWorker and manages system parameters
 * via ParameterOwner. It supports both live camera sessions and file-based batch processing.
 *
 * Requires 'std::shared_ptr' management.
 */
class DetectionModelProxy
{
public:

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionModelProxy(const std::shared_ptr<DetectionModel>& model);

    ~DetectionModelProxy() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns true if a session is on. */
    bool isSessionOn() const;

    /** @brief Returns true if the current CAMERA session is from a camera live stream. */
    bool isLiveSession() const;

    /** @brief Returns true if a session is starting. */
    bool isStartingSession() const;

    /** @brief Returns the current session type. */
    DetectionModel::SessionType sessionType() const;

    /** @brief Returns the optional Id of the currently active camera. */
    std::optional<std::string> cameraId() const;

    /** @brief Returns a copy of the detecions registry. */
    DetectionMap::Info detections() const;

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<DetectionMap::Id> removeDetection(DetectionMap::Id toRemoveId);

    /**
     * @brief Removes a specific result.
     * @return The Id of the next available result. See 'BidirectionalObjectRegistry::remove'.
     */
    std::optional<DetectionMap::Id> removeDetection(DetectionResult::Id toRemoveId);

    /** @brief Clears all stored results and original images. */
    void removeAllDetections();

    /** @brief Retrieves a temporary result from the live buffer. */
    std::optional<std::shared_ptr<DetectionResult>> getLiveDetectionResult(DetectionResult::Id id) const;

    /** @brief Returns the most recent result from the live stream. */
    std::shared_ptr<DetectionResult> getLatestLiveDetectionResult() const;

    /** @brief Returns a list of all boards that have been detected. See 'Board::isDetected'. */
    std::vector<std::shared_ptr<EvaluatedBoard>> getDetectedBoards() const;

    /** @brief Accesses the raw images associated with the detection results. */
    std::map<DetectionMap::Id, std::shared_ptr<const CvImage>> getAllOriginalImages() const;

    /** @brief Gets the result of the latest sequence evaluation. */
    std::shared_ptr<EvaluatedBoardSequence> getEvaluatedSequence() const;

    /** @brief Gets a proxy of the parameter owner. */
    ParameterOwnerProxy parameterOwner() const;

    /** @brief Gets a proxy of the message dispatcher. */
    MessageDispatcherProxy messageDispatcher() const;

    /** @brief Gets a proxy of the evaluation engine. */
    DatasetEvaluationEngineProxy evaluationEngine() const;

private:
	// Evaluator for sequence of boards evaluation.
    std::shared_ptr<DetectionModel> model_;
};
