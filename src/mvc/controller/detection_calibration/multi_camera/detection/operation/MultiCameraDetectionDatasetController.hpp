#pragma once
#include <mvc/controller/BaseController.hpp>


// Forward declarations
class MultiCameraDetectionModel;
class DetectionDatasetPanel;
class DetectionDatasetSettings;
class wxCommandEvent;


/**
 * @brief Manages the dataset and its UI.
 */
class MultiCameraDetectionDatasetController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the MultiCameraDetectionDatasetController.
     * @param model Detection model.
     * @param logger Optional logger.
     */
    MultiCameraDetectionDatasetController(
        DetectionDatasetPanel* view,
        const std::shared_ptr<MultiCameraDetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionDatasetController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** * @brief Load settings */
    void loadSettings();

    /** * @brief Save settings */
    void saveSettings();

private:
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Save Image
    void SaveImage();
    void OnSaveImage(const wxCommandEvent& event);

    // Live camera acquisition
    void AutoCapture(const wxCommandEvent& event);
    void OnAutoCapture(const wxCommandEvent& event);

private:
    // The data source and business logic.
    std::shared_ptr<MultiCameraDetectionModel> model_;

    // The UI panel.
    DetectionDatasetPanel* view_;

    //
    std::unique_ptr<DetectionDatasetSettings> settings_;
};