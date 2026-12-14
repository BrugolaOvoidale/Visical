#pragma once
#include <mvc/controller/BaseController.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set/EvaluatedFrameSet.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>


// Forward declarations
class DetectionPage;
class CameraManager;
class DetectionSettings;
class MultiCameraDetectionSetupController;
class MultiCameraDetectionOperationController;
class MultiCameraImagePreprocessController;
class MultiCameraDetectionModel;
class Message;
class wxCommandEvent;


/**
 * @brief Orchestrates the higher-level of the multi-camera detection stage.
 */
class MultiCameraDetectionController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the MultiCameraDetectionController.
     * @param view Pointer to the view.
     * @param cameraManager Shared manager for camera hardware abstraction.
     * @param rig Shared container for rig.
     * @param logger Optional logger.
     */
    MultiCameraDetectionController(
        DetectionPage* view,
		const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Retrieves the list of currently evaluated frame sets. */
    std::vector<std::shared_ptr<EvaluatedFrameSet>> getEvaluatedFrameSets() const;

private:
    // Internal initialization logic.
    void init(const std::shared_ptr<CameraManager>& cameraManager);

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    void ReloadRig();


    //-----------------------------------------------------------------------------
    // View Events
    //-----------------------------------------------------------------------------

    // Load Settings
    void LoadSettings();
    void OnLoadSettings(wxCommandEvent& event);

    // Save Settings
    void SaveSettings();
    void OnSaveSettings(wxCommandEvent& event);

    // Load Model config File
    void LoadModelConfigFile();
    void OnLoadModelConfigFile(wxCommandEvent& event);

    // Save Calib config File
    void SaveModelConfigFile();
    void OnSaveModelConfigFile(wxCommandEvent& event);

    // Image source changed
    void ImageSourceChanged(DetectionPage::ImageSource newSource);

    // Image source to file
    void OnImageSourceFile(const wxCommandEvent& event);

    // Image source to camera
    void OnImageSourceCamera(const wxCommandEvent& event);

    // Open Image preprocess frame
    void ImagePreProcess();
    void OnImagePreProcess(const wxCommandEvent& event);


    //-----------------------------------------------------------------------------
    // Model messages
    //-----------------------------------------------------------------------------

    //
    void onRigChanged(const Message& message);

private:
    //
    DetectionPage* view_;

    //
    std::unique_ptr<DetectionSettings> settings_;

    //
    std::unique_ptr<MultiCameraDetectionSetupController> setupController_;

    //
    std::unique_ptr<MultiCameraDetectionOperationController> operationController_;

    //
    std::unique_ptr<MultiCameraImagePreprocessController> imagePreprocessController_;

    //
    std::shared_ptr<MultiCameraDetectionModel> model_;

    //
    SharedObject<Rig> rig_;
};
