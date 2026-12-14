#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/multi_camera/detection/frame_set/EvaluatedFrameSet.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationResult.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <shared_object/SharedObject.hpp>


// Forward declarations
class MultiCameraCalibrationModel;
class MultiCameraCalibrationPage;
template <typename T> class MessageTaskP;
class MultiCameraCalibrationSetupController;
class MultiCameraCalibrationOperationController;
class wxCommandEvent;


/**
 * @brief Orchestrates the higher-level of the multi-camera calibration stage.
 */
class MultiCameraCalibrationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the MultiCameraCalibrationController.
     * @param view Pointer to the base calibration view.
     * @param rig Shared container for rig.
     * @param logger Optional logger.
     */
    MultiCameraCalibrationController(
        MultiCameraCalibrationPage* view,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraCalibrationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Populates the model with new sets of calibration evaluated boards.
     * @param evaluatedSets A vector of shared pointers to evaluated sets.
     * @return true if the dataset was successfully loaded.
     */
    bool setDataset(const std::vector<std::shared_ptr<EvaluatedFrameSet>>& evaluatedSets);

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Load Settings
    void LoadSettings();
    void OnLoadSettings(wxCommandEvent& event);

    // Save Settings
    void SaveSettings();
    void OnSaveSettings(wxCommandEvent& event);


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    void rigChanged();
    void onRigChanged(const Message& message);

private:
    //
    MultiCameraCalibrationPage* view_;

    //
    SharedObject<Rig> rig_;

    //
    std::unique_ptr<MultiCameraCalibrationSetupController> setupController_;

    //
    std::unique_ptr<MultiCameraCalibrationOperationController> operationController_;

    //
    std::shared_ptr<MultiCameraCalibrationModel> model_;
};
