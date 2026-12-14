#pragma once
#include <mvc/controller/BaseController.hpp>
#include <shared_object/SharedObject.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


// Forward declarations
class DetectionParametersPanel;
class ParameterOwner;
class DetectionParametersSettings;
class BaseUtility;
class ParameterChangedEvent;
class ParameterEvent;


/**
 * @brief Handles the parameters and its UI for the Detectio stage parameters.
 */
class DetectionParametersController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the DetectionParametersController.
     * @param view Pointer to the base calibration view.
     * @param boardGeometry Shared container for board geometry.
     * @param model Parameters owner.
     * @param logger Optional logger.
     */
    DetectionParametersController(
        DetectionParametersPanel* view,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<ParameterOwner>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~DetectionParametersController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** * @brief Load settings */
    void loadSettings();

    /** * @brief Save settings */
    void saveSettings();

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

    // Parameter edited
    void EditParam(const ParameterChangedEvent& event);
    void OnEditParam(ParameterChangedEvent& event);

    // Parameter reset
    void ResetParam(const ParameterEvent& event);
    void OnResetParam(ParameterEvent& event);


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    void onBoardGeometryChanged(const Message& message);

private:
    DetectionParametersPanel* view_;

    std::shared_ptr<ParameterOwner> model_;

    std::unique_ptr<DetectionParametersSettings> settings_;

    std::unique_ptr<BaseUtility> utility_;

    SharedObject<BoardGeometryConfiguration> boardGeometry_;

    BoardPattern currBoardPattern_;
};
