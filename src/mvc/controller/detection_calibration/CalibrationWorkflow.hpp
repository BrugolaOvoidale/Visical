#pragma once
#include "../BaseController.hpp"
#include <message_bus/MessageDispatcherProxy.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>


// Forward declarations
class ControllerLogger;
class CameraManager;
class CalibrationWorkflowView;
class SetupController;
class MonocularController;
class MultiCameraController;
class wxCommandEvent;



/**
 * @brief Orchestrates the end-to-end camera calibration process.
 *
 * This class acts as the main controller for the calibration UI, coordinating
 * between the SetupModel, various sub-controllers (Detection/Calibration),
 * and the wxWidgets-based view. It implements the MessageDispatcherProxy
 * to participate in the application's global message bus.
 */
class CalibrationWorkflow : public BaseController, public MessageDispatcherProxy
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Initializes the workflow with required services.
     * @param cameraManager Pointer to the service managing physical/virtual cameras.
     * @param logger Optional logging utility for workflow-specific events.
     * @throws std::invalid_argument if cameraManager is nullptr.
     */
    CalibrationWorkflow(
        CalibrationWorkflowView* view,
        const std::shared_ptr<CameraManager>& cameraManager,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CalibrationWorkflow();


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
    void init(const std::shared_ptr<CameraManager>& cameraManager);

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // 
    void RigTypeChanged();


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    bool EditedCameraId(const wxCommandEvent& event);
    void OnEditedCameraId(wxCommandEvent& event);

    //
    bool RemoveCamera(const wxCommandEvent& event);
    void OnRemoveCamera(wxCommandEvent& event);

    //
    bool RigTypeChanged(const wxCommandEvent& event);
    void OnRigTypeChanged(wxCommandEvent& event);


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    void onRigChanged(const Message& message);

private:
    CalibrationWorkflowView* view_;

    std::unique_ptr<SetupController> setupController_;

    std::unique_ptr<MonocularController> monocularController_;

    std::unique_ptr<MultiCameraController> multiCameraController_;

    std::unique_ptr<SharedObject<Rig>> rig_;
};
