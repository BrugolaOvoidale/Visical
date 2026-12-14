#pragma once
#include <mvc/controller/BaseController.hpp>
#include <shared_object/SharedObject.hpp>
#include <parameter/ParameterOwnerProxy.hpp>
#include <mvc/model/detection_calibration/common/BoardGeometryConfiguration.hpp>


// Forward declarations
class DetectionPage;
class DetectionParametersPanel;
class ParameterOwner;
class MultiCameraDetectionModel;
class DetectionParametersSettings;
class BaseUtility;
class ParameterChangedEvent;
class ParameterEvent;
class wxCommandEvent;


class MultiCameraDetectionParametersController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraDetectionParametersController(
        DetectionPage* view,
        const SharedObject<BoardGeometryConfiguration>& boardGeometry,
        const std::shared_ptr<MultiCameraDetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionParametersController();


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

    // Refresh UI
    void RefreshUI();

    //
    std::optional<ParameterOwnerProxy> getCurrentParameterOwner() const;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Parameter edited
    void EditParam(const ParameterChangedEvent& event);
    void OnEditParam(ParameterChangedEvent& event);

    // Parameter reset
    void ResetParam(const ParameterEvent& event);
    void OnResetParam(ParameterEvent& event);

    // 
    void OnUINeedRefresh(wxCommandEvent& event);


    //-----------------------------------------------------------------------------
    // Messages
    //-----------------------------------------------------------------------------

    //
    void onBoardGeometryChanged(const Message& message);

private:
    DetectionPage* view_;

    DetectionParametersPanel* detectionParametersView_;

    std::shared_ptr<MultiCameraDetectionModel> model_;

    std::unique_ptr<DetectionParametersSettings> settings_;

    std::unique_ptr<BaseUtility> utility_;

    SharedObject<BoardGeometryConfiguration> boardGeometry_;

    BoardPattern currBoardPattern_;
};
