#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <shared_object/SharedObject.hpp>


// Forward declarations
class CalibrationSetup;
class ParameterOwner;
class CalibrationSetupSettings;
class BaseUtility;
class wxCommandEvent;
class ParameterChangedEvent;
class ParameterEvent;


/**
 * @brief Handles the multi-camera calibration parameters.
 */
class MultiCameraCalibrationSetupController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraCalibrationSetupController(
        CalibrationSetup* view,
        const std::shared_ptr<ParameterOwner>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraCalibrationSetupController();

private:
    // Internal initialization logic.
    void init();
     
    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // Refresh parameters from model.
    void ReloadParameters();


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Load Settings
    void LoadSettings();
    void OnLoadSettings(wxCommandEvent& event);

    // Save Settings
    void SaveSettings();
    void OnSaveSettings(wxCommandEvent& event);

    // Load Model config File
    void doLoadModelConfigFile(const std::string& filePath);
    void LoadModelConfigFile();
    void OnLoadModelConfigFile(const wxCommandEvent& event);

    // Save Calib config File
    void doSaveModelConfigFile(const std::string& filePath);
    void SaveModelConfigFile();
    void OnSaveModelConfigFile(const wxCommandEvent& event);

    // Parameter edited
    void EditParam(const ParameterChangedEvent& event);
    void OnEditParam(ParameterChangedEvent& event);

    // Parameter reset
    void ResetParam(const ParameterEvent& event);
    void OnResetParam(ParameterEvent& event);

private:
    CalibrationSetup* view_;

    std::shared_ptr<ParameterOwner> model_;

    std::unique_ptr<CalibrationSetupSettings> settings_;

    std::unique_ptr<BaseUtility> utility_;
};
