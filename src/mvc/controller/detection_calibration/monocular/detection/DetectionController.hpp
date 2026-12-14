#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/EvaluatedBoard.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/view/detection_calibration/monocular/detection/DetectionPage.hpp>
#include <calibration/CameraIntrinsics.hpp>


// Forward declarations
class DetectionPage;
class CameraManager;
template <typename T> class SharedObject;
class DetectionSettings;
class DetectionSetupController;
class DetectionOperationController;
class ImagePreprocessController;
class DetectionModel;
class wxCommandEvent;


/**
 * @brief Orchestrates the higher-level of the detection stage.
 */
class DetectionController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the DetectionController.
     * @param view Pointer to the base calibration view.
     * @param cameraManager Shared manager for camera hardware abstraction.
     * @param rig Shared container for the rig.
     * @param logger Optional logger.
     */
    DetectionController(
        DetectionPage* view,
		const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~DetectionController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Retrieves the list of currently evaluated calibration boards. */
    std::vector<std::shared_ptr<EvaluatedBoard>> getEvaluatedBoards() const;

private:
    // Internal initialization logic.
    void init(
        const std::shared_ptr<CameraManager>& cameraManager,
        const SharedObject<Rig>& rig
    );

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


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

private:
    //
    DetectionPage* view_;

    //
    std::unique_ptr<DetectionSettings> settings_;

    //
    std::unique_ptr<DetectionSetupController> setupController_;

    //
    std::unique_ptr<DetectionOperationController> operationController_;

    //
    std::unique_ptr<ImagePreprocessController> imagePreprocessController_;

    //
    std::shared_ptr<DetectionModel> model_;
};
