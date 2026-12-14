#pragma once
#include <mvc/controller/Settings.hpp>
#include <mvc/controller/ModelSettings.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Manages configuration paths and plugin settings
 * for the parameters in the Calibration Stage.
 */
class CalibrationSetupSettings : public Settings, public ModelSettings
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------

    struct DTO {
        bool autoCalibOnNewDataset = false;
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationSetupSettings(const std::string& moduleDir);

    ~CalibrationSetupSettings() = default;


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
