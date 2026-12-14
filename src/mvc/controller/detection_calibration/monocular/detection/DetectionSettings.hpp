#pragma once
#include <mvc/controller/Settings.hpp>
#include <task_result/TaskResult.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>


/**
 * @brief Manages configuration paths and plugin settings for the Detection Stage.
 *
 * This class extends Settings to provide specific handling for
 * board and sequence plugins.
 */
class DetectionSettings : public Settings
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionSettings(const std::string& moduleDir);

    ~DetectionSettings();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Loads the detection settings from the default JSON path.
     * @return A TaskResult containing the Loaded struct if successful,
     * or error details on failure.
     */
    TaskResultP<DetectionPage::ImageSource> loadSettings();

    /**
     * @brief Persists the provided settings to the local JSON configuration file.
     * @return TaskResult indicating success or the specific cause of persistence failure.
     */
    TaskResult saveSettings(DetectionPage::ImageSource imgSrc) const;
};
