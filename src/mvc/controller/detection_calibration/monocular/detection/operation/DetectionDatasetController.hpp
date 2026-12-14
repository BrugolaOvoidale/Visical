#pragma once
#include <mvc/controller/BaseController.hpp>


// Forward declarations
class DetectionModel;
class DetectionDatasetPanel;
class DetectionDatasetSettings;
class DetectionDatasetUtility;
class wxCommandEvent;


/**
 * @brief Manages the dataset and its UI.
 */
class DetectionDatasetController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the DetectionDatasetController.
     * @param logger Optional logger.
     */
    DetectionDatasetController(
        DetectionDatasetPanel* view,
        const std::shared_ptr<DetectionModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~DetectionDatasetController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Loads settings. */
    void loadSettings();

    /** @brief Saves settings. */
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
    std::shared_ptr<DetectionModel> model_;

    // The UI panel.
    DetectionDatasetPanel* view_;

    //
    std::unique_ptr<DetectionDatasetSettings> settings_;

    // Helper functions.
    std::unique_ptr<DetectionDatasetUtility> utility_;
};