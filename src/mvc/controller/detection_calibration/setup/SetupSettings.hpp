#pragma once
#include <mvc/controller/Settings.hpp>
#include <mvc/controller/ModelSettings.hpp>
#include <mvc/view/detection_calibration/setup/rig/RigPanel.hpp>
#include <task_result/TaskResult.hpp>
#include <calibration/CameraIntrinsics.hpp>


/**
 * @brief Manages the persistence and retrieval of configuration for the calibration workflow.
 *
 * It extends BaseControllerSettings to provide module-specific directory structures
 * and file naming conventions.
 */
class SetupSettings : public Settings, public ModelSettings
{
public:
    //-----------------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------------
    
    struct DTO {
        CameraIntrinsics::Mode camIntrinsicsMode;
        RigPanel::RigType rigType;
    };

    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    SetupSettings();

    ~SetupSettings() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Loads settings from the default filesystem location.
     * @return A TaskResult containing the CameraIntrinsics::Mode struct if successful,
     * or error details on failure.
     */
    TaskResultP<DTO> loadSettings();

    /**
     * @brief Updates and persists the calibration workflow configuration.
     * @param calibMode The selected calibration mode.
     * @return TaskResult indicating the outcome of the disk write operation.
     */
    TaskResult saveSettings(DTO data) const;
};
