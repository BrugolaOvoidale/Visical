#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board/EvaluatedBoard.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationResult.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <calibration/CameraIntrinsics.hpp>
#include <shared_object/SharedObject.hpp>


// Forward declarations
class CalibrationModel;
class CalibrationPage;
template <typename T> class MessageTaskP;
class CalibrationPage;
class CalibrationSetupController;
class CalibrationOperationController;
class wxCommandEvent;


/**
 * @brief Orchestrates the higher-level of the calibration stage.
 */
class CalibrationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the CalibrationController.
     * @param view Pointer to the base calibration view.
     * @param rig Shared container for rig.
     * @param logger Optional logger.
     */
    CalibrationController(
        CalibrationPage* view,
        const SharedObject<Rig>& rig,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CalibrationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Populates the model with a new set of calibration evaluated boards.
     * @param evaluatedBoards A vector of shared pointers to evaluated boards.
     * @return true if the dataset was successfully loaded.
     */
    bool setDataset(
        const std::vector<std::shared_ptr<EvaluatedBoard>>& evaluatedBoards,
        const std::string& tag = Rig::DUMMY_TAG
    );

private:
    // Internal initialization logic.
    void init(const SharedObject<Rig>& rigc);

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


    //-----------------------------------------------------------------------------
    // Model messages
    //-----------------------------------------------------------------------------

    // Load Settings
    void LoadSettings();
    void OnLoadSettings(wxCommandEvent& event);

    // Save Settings
    void SaveSettings();
    void OnSaveSettings(wxCommandEvent& event);

    //
    void cameraCalibration(const MessageTaskP<CalibrationResult>& message);
    void onCameraCalibration(const MessageTaskP<CalibrationResult>& message);

    //
    void cameraReevaluation(const MessageP<EvaluatedCalibratedCamera>& message);
    void onCameraReevaluation(const MessageP<EvaluatedCalibratedCamera>& message);

    //
    void rigChanged();
    void onRigChanged(const Message& message);

private:
    //
    CalibrationPage* view_;

    //
    SharedObject<Rig> rig_;

    //
    std::unique_ptr<CalibrationSetupController> setupController_;

    //
    std::unique_ptr<CalibrationOperationController> operationController_;

    //
    std::shared_ptr<CalibrationModel> model_;
};
