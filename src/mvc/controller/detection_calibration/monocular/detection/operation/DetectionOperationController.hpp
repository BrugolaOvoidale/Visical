#pragma once
#include <mvc/controller/BaseController.hpp>
#include <wx/string.h>
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionMap.hpp>
#include "DetectionOperationUtility.hpp"



// Forward declarations
class DetectionModel;
class CameraManager;
class DetectionOperation;
class DetectionOperationSettings;
class DetectionViewState;
class DetectionDatasetController;
class EvaluationController;
class wxCommandEvent;
class PixelEvent;
class Message;
class MessageTask;
template<typename T> class MessageP;
class UiTickProxy;
class DatasetEntryEvent;
class PluginRenderer;


/**
 * @brief Orchestrates the calibration board detection process.
 *
 * This controller manages the lifecycle of board detection (DetectionModel),
 * and the user interface.
 */
class DetectionOperationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the DetectionOperationController.
     * @param logger Optional logger.
     */
    DetectionOperationController(
        DetectionOperation* view,
        const std::shared_ptr<DetectionModel>& model,
        const std::shared_ptr<CameraManager>& cameraManager,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~DetectionOperationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Loads settings. */
    void loadSettings();

    /** @brief Saves settings. */
    void saveSettings();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    // Main UI update loop handler, called on every tick of the UI thread.
    void OnUiTick();

    // Increments the internal counter of active background detection tasks and triggers the countdown.
    void addDetectionTask();

    // Decrements the task counter and checks for completion.
    void completeDetectionTask();

    // Triggers the countdown.
    void requestStartTimer();

    // Checks if the controller can stop the UI throttle thread.
    bool canIdle();

    /**
     * @brief Updates an existing board entry with new detection results.
     * @param id The registry Id of the board.
     * @param boardRes The new detection data to apply.
     */
    void UpdateBoard(
        std::uint32_t id,
        const std::shared_ptr<DetectionResult>& boardRes
    );

    // Updates the UI with the latest results from processed plugins.
    void UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults);

    //
    wxString GetCurrentCamera() const;

    //
    void cook(const DetectionMap::Entry& boardRes);

    //
    BoardRenderer::DrawOptions getDrawOptions() const;

    //
    std::optional<CvImage> getCurrentImage() const;

    //
    void updateFovCoveragePlugin(const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence) const;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------

    // Select Board
    void SelectEntry(const DatasetEntryEvent& event);
    void OnSelectBoard(const DatasetEntryEvent& event);

    // Load Image
    void LoadImg();
    void OnLoadImage(const wxCommandEvent& event);

    // Camera changed
    void CameraChanged();
    void OnCameraChanged(const wxCommandEvent& event);

    // Snap
    void Snap();
    void OnSnap(const wxCommandEvent& event);

    // Live camera acquisition
    void Live();
    void OnLive(const wxCommandEvent& event);

    // Stop session
    void StopSession();
    void OnStopSession(const wxCommandEvent& event);

    // Remove Board
    void RemoveEntry(const DatasetEntryEvent& event);
    void OnRemoveBoard(DatasetEntryEvent& event);

    // Remove All Boards
    void ClearSessionView();
    void RemoveAllBoards();
    void OnRemoveAllBoards(wxCommandEvent& event);

    // Show plugin debug result
    void ShowPerBoardDebugResult(const wxCommandEvent& event);
    void OnShowPerBoardDebugResult(const wxCommandEvent& event);

    // Show plugin debug result
    void ShowPerSequenceDebugResult(const wxCommandEvent& event);
    void OnShowPerSequenceDebugResult(const wxCommandEvent& event);

    // Draw options changed
    void DrawOptionsChanged() const;
    void OnDrawOptionChanged(wxCommandEvent& event);

    //-----------------------------------------------------------------------------
    // Model messages
    //-----------------------------------------------------------------------------

    //
    void boardDetectionFromImage(const MessageTask& message);
    void onBoardDetectionFromImage(const MessageTask& message);

    //
    void boardDetectionFromSnap(const MessageTask& message);
    void onBoardDetectionFromSnap(const MessageTask& message);

    //
    void boardFromLive(const MessageTask& message);
    void onBoardFromLive(const MessageTask& message);

    //
    void boardReDetection(const MessageTask& message);
    void onBoardReDetection(const MessageTask& message);

    //
    void boardReEvaluation(const MessageTask& message);
    void onBoardReEvaluation(const MessageTask& message);

    //
    void boardStored(const MessageP<DetectionMap::Entry>& message);
    void onBoardStored(const MessageP<DetectionMap::Entry>& message);

    //
    void boardUpdate(const MessageP<DetectionMap::Entry>& message);
    void onBoardUpdate(const MessageP<DetectionMap::Entry>& message);

    //
    void boardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message);
    void onBoardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message);

    //
    void onSessionCleared(const Message& message);

private:
    // The data source and business logic.
    std::shared_ptr<DetectionModel> model_;

    // The UI panel.
    DetectionOperation* view_;

    // Configuration.
    std::unique_ptr<DetectionOperationSettings> settings_;

    //
    std::unique_ptr<DetectionOperationUtility> utility_;

    // State management.
    std::unique_ptr<DetectionViewState> viewState_;

    //
    std::unique_ptr<DetectionDatasetController> datasetController_;

    //
    std::unique_ptr<EvaluationController> evaluationController_;

    //
    std::shared_ptr<CameraManager> cameraManager_;

    // Handles periodic UI refreshes when detections are in progress.
    std::unique_ptr<UiTickProxy> uiTickProxy_;

    // Number of detection tasks in progress, used to manage the UI throttle.
    std::atomic<uint32_t> tasks_{ 0 };

    //
    std::unique_ptr<PluginRenderer> pluginRenderer_;
};
