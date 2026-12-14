#pragma once
#include <mvc/controller/BaseController.hpp>
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>
#include "MultiCameraDetectionOperationUtility.hpp"


// Forward declarations
class CameraManager;
class MultiCameraDetectionModel;
class DatasetEntryEvent;
class PixelEvent;
template<typename T> class MessageP;
template<typename T> class SharedObject;
class Message;
class MessageTask;
class MultiCameraEvaluationController;
class DetectionOperation;
class DetectionOperationSettings;
class DetectionOperationUtility;
class MultiCameraDetectionViewState;
class MultiCameraDetectionDatasetController;
class UiTickProxy;
class wxCommandEvent;
class IDetectionViewMode;
class MonocularDetectionViewMode;
class MultiCameraDetectionViewMode;


/**
* @brief Orchestrates the frame-set detection process.
*
* This controller manages the lifecycle of frame-set detection (MultiCameraDetectionModel),
* and the UI.
*/
class MultiCameraDetectionOperationController : public BaseController
{
public:
   //-----------------------------------------------------------------------------
   // Constructor/Destructor
   //-----------------------------------------------------------------------------

   /**
    * @brief Constructor for the MultiCameraDetectionOperationController.
    * @param view Pointer to the base calibration view.
    * @param model Detection model.
    * @param rig Shared container for rig.
    * @param logger Optional logger.
    */
   MultiCameraDetectionOperationController(
       DetectionOperation* view,
       const std::shared_ptr<MultiCameraDetectionModel>& model,
       const SharedObject<Rig>& rig,
       const std::shared_ptr<Logger>& logger = nullptr
   );

   ~MultiCameraDetectionOperationController();


   //-----------------------------------------------------------------------------
   // Class operators
   //-----------------------------------------------------------------------------

   /** @brief Refreshes the managed UI. */
   void RefreshUI();

   /** * @brief Load settings */
   void loadSettings();

   /** * @brief Save settings */
   void saveSettings();

private:
   // Internal initialization logic.
   void init(const SharedObject<Rig>& rig);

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

   //
   void cook(const EvaluatedFrameSetMap::Entry& frameSetRes);

   //
   BoardRenderer::DrawOptions getDrawOptions() const;

   //
   std::shared_ptr<IDetectionViewMode> mode() const;


   //-----------------------------------------------------------------------------
   // View events
   //-----------------------------------------------------------------------------

   // Select Entry
   void OnSelectEntry(const DatasetEntryEvent& event);

   // Remove Board
   void OnRemoveEntry(const DatasetEntryEvent& event);

   // Remove All Entries
   void RemoveAllEntries();
   void OnRemoveAllEntries(const wxCommandEvent& event);

   // Load Image
   void LoadImg();
   void OnLoadImage(const wxCommandEvent& event);

   // Camera changed
   void OnCameraChanged(wxCommandEvent& event);

   //
   void OnShowAllDisplay(wxCommandEvent& event);

   // Live rig acquisition
   void Live();
   void OnLive(const wxCommandEvent& event);

   // Snap rig acquisition
   void Snap();
   void OnSnap(const wxCommandEvent& event);

   // Stop session
   void StopSession();
   void OnStopSession(const wxCommandEvent& event);

   // Show plugin debug result
   void OnShowPerEntryDebugResult(const wxCommandEvent& event);

   // Show plugin debug result
   void OnShowPerSequenceDebugResult(const wxCommandEvent& event);

   //
   void DrawOptionsChanged() const;
   void OnDrawOptionChanged(wxCommandEvent& event);


   //-----------------------------------------------------------------------------
   // Model messages
   //-----------------------------------------------------------------------------

   //
   void frameSetFromImage(const MessageTask& message);
   void onFrameSetFromImage(const MessageTask& message);

   //
   void frameSetFromLive(const MessageTask& message);
   void onFrameSetFromLive(const MessageTask& message);

   //
   void frameSetStored(const MessageP<EvaluatedFrameSetMap::Entry>& message);
   void onFrameSetStored(const MessageP<EvaluatedFrameSetMap::Entry>& message);

   //
   void frameSetUpdate(const MessageTask& message);
   void onFrameSetUpdate(const MessageTask& message);

   //
   void frameSetUpdated(const MessageP<EvaluatedFrameSetMap::Entry>& message);
   void onFrameSetUpdated(const MessageP<EvaluatedFrameSetMap::Entry>& message);

   //
   void frameSetRemoved(const MessageP<EvaluatedFrameSetMap::Entry>& message);
   void onFrameSetRemoved(const MessageP<EvaluatedFrameSetMap::Entry>& message);

   //
   void frameSetSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedFrameSetSequence>>& message);
   void onFrameSetSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedFrameSetSequence>>& message);

   //
   void boardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message);
   void onBoardSequenceReEvaluated(const MessageP<std::shared_ptr<EvaluatedBoardSequence>>& message);

   //
   void onSessionCleared(const Message& message);

private:
   // The data source and business logic.
   std::shared_ptr<MultiCameraDetectionModel> model_;

   // The UI panel.
   DetectionOperation* view_;

   // Configuration.
   std::unique_ptr<DetectionOperationSettings> settings_;

   // Helper functions for detection.
   std::shared_ptr<MultiCameraDetectionOperationUtility> utility_;

   // Helper functions for monocular detection.
   std::unique_ptr<DetectionOperationUtility> monocularUtility_;

   //
   std::shared_ptr<MultiCameraDetectionViewState> viewState_;

   //
   std::unique_ptr<MultiCameraDetectionDatasetController> datasetController_;

   //
   std::unique_ptr<MultiCameraEvaluationController> evaluationController_;

   // Handles periodic UI refreshes when detections are in progress.
   std::unique_ptr<UiTickProxy> uiTickProxy_;

	// Number of detection tasks in progress, used to manage the UI throttle.
   std::atomic<uint32_t> tasks_{ 0 };

   //
   std::shared_ptr<MonocularDetectionViewMode> monocularMode_;

   //
   std::shared_ptr<MultiCameraDetectionViewMode> multiMode_;
};
