#pragma once
#include <mvc/controller/BaseController.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


// Forward declarations
class DetectionSetup;
class ParameterOwner;
class GeometryController;
class DetectionParametersController;
class wxCommandEvent;


/**
 * @brief Handles the higher-level Detection stage parameters.
 */
class DetectionSetupController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    DetectionSetupController(
        DetectionSetup* view,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<ParameterOwner>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~DetectionSetupController();

private:
    // Internal initialization logic.
    void init(
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<ParameterOwner>& model
    );

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


    //-----------------------------------------------------------------------------
    // View Events
    //-----------------------------------------------------------------------------

    // Load Settings
    void OnLoadSettings(wxCommandEvent& event);

    // Save Settings
    void OnSaveSettings(wxCommandEvent& event);

    // Load Model config File
    void LoadModelConfigFile();
    void OnLoadModelConfigFile(wxCommandEvent& event);

    // Save Calib config File
    void SaveModelConfigFile();
    void OnSaveModelConfigFile(wxCommandEvent& event);

private:
    DetectionSetup* view_;

    std::unique_ptr<GeometryController> geometryController_;

    std::unique_ptr<DetectionParametersController> detectionParametersController_;
};
