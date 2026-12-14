#pragma once
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionMap.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Utility class providing helper operations for calibration datasets.
 */
class CalibrationDatasetUtility
{
public:
    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Persists detection images to the disk.
     * @param path The directory path where images will be saved.
     * @param results A map of detection IDs to their respective results.
     * @return TaskResult indicating success or failure of the I/O operation.
     */
    static TaskResult saveImages(
        const std::string& path,
        const std::map<DetectionMap::Id, std::shared_ptr<DetectionResult>>& results
    );
};
