#pragma once
#include <mvc/controller/Settings.hpp>
#include <task_result/TaskResult.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>


/**
 * @brief Manages configuration paths settings for the Calibration Stage.
 */
class CalibrationOperationSettings : public Settings
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------
    
    struct DTO {
        bool drawBoard = false;
		bool drawMarks = false;
        bool drawWCS = false;
    };


    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationOperationSettings(
        const std::string& moduleDir,
	    const std::string& settingsFile
    );

    ~CalibrationOperationSettings();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Loads the detection settings from the default JSON path.
     * @return A TaskResult containing the Loaded struct if successful,
     * or error details on failure.
     */
    TaskResultP<DTO> loadSettings();

    /**
     * @brief Persists the provided settings to the local JSON configuration file.
     * @return TaskResult indicating success or the specific cause of persistence failure.
     */
    TaskResult saveSettings(const DTO& data) const;
};
