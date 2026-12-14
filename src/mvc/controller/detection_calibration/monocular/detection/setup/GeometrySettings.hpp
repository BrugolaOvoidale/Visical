#pragma once
#include <mvc/controller/Settings.hpp>
#include <mvc/controller/ModelSettings.hpp>
#include <task_result/TaskResult.hpp>


/**
 * @brief Manages settings for the board geometry.
 */
class GeometrySettings : public Settings, public ModelSettings
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    GeometrySettings(const std::string& moduleDir);

    ~GeometrySettings();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Loads the settings from the JSON path.
     * @return A TaskResult containing the Loaded struct if successful,
     * or error details on failure.
     */
    TaskResult loadSettings();

    /**
     * @brief Persists the provided settings to the local JSON configuration file.
     * @return TaskResult indicating success or the specific cause of persistence failure.
     */
    TaskResult saveSettings() const;
};
