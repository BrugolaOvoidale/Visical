#pragma once
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionMap.hpp>
#include <task_result/TaskResult.hpp>


// Forward declarations
class ProgressReporter;


/**
 * @brief Handles side-functions for the dataset in the Detection module.
 */
class DetectionDatasetUtility
{
public:
    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Persists detection images to the disk.
     * @param path The directory path where images will be saved.
     * @param results A map of detection IDs to their respective results.
     * @param reporter Optional progress reporter.
     * @return TaskResult indicating success or failure of the I/O operation.
     */
    static TaskResult saveImages(
        const std::string& path,
        const std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>>& results,
        std::shared_ptr<ProgressReporter> reporter = nullptr
    );
};
