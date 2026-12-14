#pragma once
#include <mvc/model/detection_calibration/multi_camera/detection/EvaluatedFrameSetMap.hpp>
#include <task_result/TaskResult.hpp>


// Forward declarations
class ProgressReporter;


/**
 * @brief Handles side-functions of the multi-camera detection module.
 */
class MultiCameraDetectionDatasetUtility
{
public:
    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Persists detection images to the disk.
     * @param path The directory path where images will be saved.
     * @param results A map of detection IDs to their respective results.
     * @param reporter Progress reporter.
     * @return TaskResult indicating success or failure of the I/O operation.
     */
    static TaskResult saveImages(
        const std::string& path,
        const std::map<EvaluatedFrameSetMap::Id, std::shared_ptr<EvaluatedFrameSet>>& results,
        std::shared_ptr<ProgressReporter> reporter = nullptr
    );
};
