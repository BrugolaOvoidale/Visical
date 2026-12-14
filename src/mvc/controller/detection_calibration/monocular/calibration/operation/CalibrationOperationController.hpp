#pragma once
#include <mvc/controller/BaseController.hpp>
#include <calibration/BoardRenderer.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/BoardMap.hpp>
#include <mvc/model/detection_calibration/monocular/calibration/CalibrationResult.hpp>



// Forward declarations
class CalibrationModel;
class CalibrationOperation;
class CalibrationOperationSettings;
class EvaluationController;
class EvaluatedCalibratedBoardEntry;
class PluginResult;
class DatasetEntryEvent;
class wxCommandEvent;
template<typename T> class MessageP;
template<typename T> class MessageTaskP;
class PluginRenderer;


/**
 * @brief Orchestrates the camera calibration process.
 *
 * This controller manages the camera calibration (CalibrationModel),
 * and the user interface.
 */
class CalibrationOperationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs a CalibrationOperationController instance.
     * @param view View panel associated with this controller.
     * @param model Calibration model holding state and logic.
     * @param logger Optional logger instance.
     */
    CalibrationOperationController(
        CalibrationOperation* view,
        const std::shared_ptr<CalibrationModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CalibrationOperationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Sets a new dataset of detected boards and optionally starts calibration.
     * @param boards Detected boards to load into the dataset.
     * @param tag Dataset identifier tag.
     * @param startCalibration If true, starts calibration immediately after loading.
     */
    void setDataset(
        const std::vector<std::shared_ptr<Board>>& boards,
        const std::string& tag,
        bool startCalibration = false
    );

    /** @brief Loads settings. */
    void loadSettings();

    /** @brief Saves settings. */
    void saveSettings();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    /**
     * @brief Updates an existing board entry with new calibrated board. Append if not present.
     * @param evalCalibBoard The new calibrated board data to apply.
     */
    void UpdateBoard(const EvaluatedCalibratedBoardEntry& evalCalibBoard);

    /**
     * @brief Updates an existing board entry with new detected board. Append if not present.
     * @param board The new detected board data to apply.ì
     */
    void UpdateBoard(const BoardMap::Entry& board);

    /**
     * @brief Updates an existing board entry with new calibrated boards. Append if not present.
     * @param evalCalibBoards The new calibrated boards.
     */
    void UpdateBoards(const std::vector<EvaluatedCalibratedBoardEntry>& evalCalibBoards);

    /**
     * @brief Updates an existing board entry with new detected boards. Append if not present.
     * @param boards The new detected boards.
     */
    void UpdateBoards(const std::map<BoardMap::Id, std::shared_ptr<Board>>& boards);

    // Updates the UI with the latest results from processed plugins.
    void UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults);

    //
    void UpdateCalibration(const CalibrationResult& calibrationResult);

    //
    void ClearCalibration();

    //
    BoardRenderer::DrawOptions getDrawOptions() const;

    //
    std::optional<CvImage> getCurrentImage() const;

    //
    void updateFovCoveragePlugin(const EvaluatedCalibratedCamera& evaluatedCamera) const;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------
    
    // Select Board
    void SelectEntry(const DatasetEntryEvent& event);
    void OnSelectBoard(const DatasetEntryEvent& event);
    
    // Set active Board
    void SetActiveBoard(const DatasetEntryEvent& event);
    void OnSetActiveBoard(const DatasetEntryEvent& event);

    // Set active Board
    void DatasetAction(const wxCommandEvent& event);
    void OnDatasetAction(const wxCommandEvent& event);

    //
    void StartCalibration();
    void OnStartCalibration(const wxCommandEvent& event);

    //
    void SaveCalibration();
    void OnSaveCalibration(const wxCommandEvent& event);

    // Show plugin debug result
    void ShowPerSequenceDebugResult(const wxCommandEvent& event);
    void OnShowPerSequenceDebugResult(const wxCommandEvent& event);

    //
    void Undistort(const wxCommandEvent& event);
    void OnUndistort(const wxCommandEvent& event);

    //
    void DrawOptionsChanged() const;
    void OnDrawOptionChanged(wxCommandEvent& event);

    //-----------------------------------------------------------------------------
    // Model messages
    //-----------------------------------------------------------------------------

    void cameraCalibration(const MessageTaskP<CalibrationResult>& msg);
    void onCameraCalibration(const MessageTaskP<CalibrationResult>& msg);

    void calibrationBoardReevaluated(const MessageP<std::vector<EvaluatedCalibratedBoardEntry>>& msg);
    void onCalibrationBoardReevaluated(const MessageP<std::vector<EvaluatedCalibratedBoardEntry>>& msg);

    void camModelReevaluated(const MessageP<EvaluatedCalibratedCamera>& msg);
    void onCamModelReevaluated(const MessageP<EvaluatedCalibratedCamera>& msg);

private:
    // The data source and business logic.
    std::shared_ptr<CalibrationModel> model_;

    // The UI panel.
    CalibrationOperation* view_;

    // Configuration.
    std::shared_ptr<CalibrationOperationSettings> settings_;

    //
    std::unique_ptr<EvaluationController> evaluationController_;

    //
    std::unique_ptr<PluginRenderer> pluginRenderer_;
};
