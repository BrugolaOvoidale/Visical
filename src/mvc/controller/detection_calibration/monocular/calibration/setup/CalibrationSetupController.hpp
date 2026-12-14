#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <shared_object/SharedObject.hpp>


// Forward declarations
class CalibrationSetup;
class CalibrationModel;
class CalibrationSetupSettings;
class BaseUtility;
template <typename T> class SharedObject;
class wxCommandEvent;
class ParameterChangedEvent;
class ParameterEvent;


/**
 * @brief Handles the camera calibration parameters.
 */
class CalibrationSetupController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    CalibrationSetupController(
        CalibrationSetup* view,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<CalibrationModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CalibrationSetupController();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // Refresh view, if needed.
    void RefreshView();
     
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


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    // Load Settings
    void onRigChanged(const Message& message);

    // Model loaded a new dataset
    void onNewDataset(const Message& message);

private:
    CalibrationSetup* view_;

    std::shared_ptr<CalibrationModel> model_;

    std::unique_ptr<CalibrationSetupSettings> settings_;

    std::unique_ptr<BaseUtility> utility_;

    SharedObject<Rig> rig_;

    DistortionModel::Type currDistortionType_{ DistortionModel::Type::TILTED };
};
