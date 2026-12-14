#pragma once
#include <parameter/ParameterOwnerProxy.hpp>
#include <mvc/controller/BaseController.hpp>


// Forward declarations
class CamerasPanel;
class MultiCameraDetectionModel;
class ImagePreprocess;
class ParameterOwner;
class ParameterChangedEvent;
class ParameterEvent;
class wxCommandEvent;


/**
 * @brief Bridge image preprocessing action between Model and UI.
 */
class MultiCameraImagePreprocessController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    MultiCameraImagePreprocessController(
        CamerasPanel* camerasPanel,
        const std::shared_ptr<MultiCameraDetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraImagePreprocessController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** * @brief Ensures visibility of the frame. */
    void OpenView() const;

    // Refresh parameters from model.
    void ReloadParameters();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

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

private:
    // The UI panel.
    CamerasPanel* camerasPanel_;

    //
    ImagePreprocess* imagePreprocessView_;

    //
    std::shared_ptr<MultiCameraDetectionModel> model_;
};
