#pragma once
#include <mvc/controller/BaseController.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


// Forward declarations
class DetectionPage;
class MultiCameraDetectionModel;
class GeometryController;
class MultiCameraDetectionParametersController;
class wxCommandEvent;


class MultiCameraDetectionSetupController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraDetectionSetupController(
        DetectionPage* view,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<MultiCameraDetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionSetupController();

private:
    // Internal initialization logic.
    void init(
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<MultiCameraDetectionModel>& model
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
    //
    DetectionPage* view_;

    //
    std::unique_ptr<GeometryController> geometryController_;

    //
    std::unique_ptr<MultiCameraDetectionParametersController> detectionParametersController_;
};
