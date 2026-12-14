#pragma once
#include <wx/string.h>
#include <mvc/controller/BaseController.hpp>
#include <message_bus/MessageDispatcherProxy.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>


// Forward declarations
class ControllerLogger;
template <typename T> class SharedObject;
class wxCommandEvent;
class ParameterEvent;
class ParameterChangedEvent;
class SetupPage;
class SetupModel;
class BaseUtility;
class SetupSettings;
class ParameterOwner;


/**
 * @brief Controller for the camera calibration setup view and model.
 *
 * Coordinates between SetupPage, SetupModel, and SetupSettings, handles UI
 * and parameter events, and participates in the message bus via
 * MessageDispatcherProxy.
 */
class SetupController : public BaseController, public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------
    
    /**
     * @brief Constructs the setup controller.
     * @param view View instance managed by the controller.
     * @param rig Shared rig object used by the setup workflow.
     * @param logger Optional logger.
     */
    SetupController(
        SetupPage* view,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~SetupController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Externally set the current rig.
     * @param camerasIds Unique identifiers of the cameras.
     */
    void setRig(const std::vector<std::string>& camerasIds);

private:
    // Internal initialization routine called by the constructor.
    void init(const SharedObject<Rig>& rig);

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // Refreshes parameters from the settings/model into the UI views.
    void ReloadParameters();

    void ReloadCameraIntrinsics();

    void ReloadDistortionParameters();

    void ReloadCameraMatrix();

    void ReloadRig();

    wxString BuildPlaceholderCameraId() const;

    std::shared_ptr<ParameterOwner> getCurrentParameterOwner() const;

    CameraIntrinsics::Mode getCurrentCameraIntrinsicsMode() const;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Load Settings
    void LoadSettings();
    void OnLoadSettings(const wxCommandEvent& event);

    // Save Settings
    void SaveSettings();
    void OnSaveSettings(const wxCommandEvent& event);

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

    // Camera intrinsics camera changed
    void ChangeCamera(const wxCommandEvent& event);
    void OnChangeCamera(const wxCommandEvent& event);

    // Automatic mode
    void AutomaticMode(const wxCommandEvent& event);
    void OnAutomaticMode(const wxCommandEvent& event);

    // From hardware mode
    void FromHardwareMode(const wxCommandEvent& event);
    void OnFromHardwareMode(const wxCommandEvent& event);

    // Free mode
    void FreeMode(const wxCommandEvent& event);
    void OnFreeMode(const wxCommandEvent& event);

    // Add camera on rig
    void OnAddCamera(const wxCommandEvent& event);

    // Remove camera on rig
    void OnRemoveCamera(const wxCommandEvent& event);

    // Rig type changed
    void OnRigTypeChanged(const wxCommandEvent& event);

    // Rig changed
    void OnRigChanged(const wxCommandEvent& event);

private:
    SetupPage* view_;

    std::shared_ptr<SetupModel> model_;

    std::unique_ptr<BaseUtility> utility_;

    std::unique_ptr<SetupSettings> settings_;
};
