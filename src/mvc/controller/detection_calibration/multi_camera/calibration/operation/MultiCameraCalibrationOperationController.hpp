#pragma once
#include <mvc/controller/BaseController.hpp>
#include <calibration/BoardRenderer.hpp>
#include <frame_set/FrameSet.hpp>
#include <mvc/model/detection_calibration/common/Rig.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/FrameSetMap.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/EvaluatedCalibratedFrameSetEntry.hpp>
#include <mvc/model/detection_calibration/multi_camera/calibration/calibrated_rig/EvaluatedCalibratedRig.hpp>
#include "MultiCameraCalibrationOperationUtility.hpp"


// Forward declarations
class MultiCameraCalibrationModel;
class MultiCameraCalibrationOperation;
class CalibrationOperationSettings;
class DetectionFrameSetResult;
class DetectionResult;
class EvaluationController;
class PluginResult;
class DatasetEntryEvent;
class wxCommandEvent;
template<typename T> class MessageP;
template<typename T> class MessageTaskP;
class PluginRenderer;


/**
 * @brief Orchestrates the calibration process and its UI.
 */
class MultiCameraCalibrationOperationController : public BaseController
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructor for the MultiCameraCalibrationOperationController.
     * @param model Calibration model.
     * @param logger Optional logger.
     */
    MultiCameraCalibrationOperationController(
        MultiCameraCalibrationOperation* view,
        const std::shared_ptr<MultiCameraCalibrationModel>& model,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraCalibrationOperationController();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Populates the model with a new set of calibration entry sets.
     * @param sets A vector of shared pointers to calibration entry sets.
     */
    void setDataset(
        const std::vector<std::shared_ptr<DetectionFrameSetResult>>& sets,
        bool startCalibration = false
    );

    void loadSettings();

    void saveSettings();

private:
    // Internal initialization logic.
    void init();

    // Gracefuly shutdown internal resources.
    void shutdownImpl() override;

    /**
     * @brief Updates an existing entry with new entry. Append if not present.
     * @param entry The new detected entry data to apply.ì
     */
    void UpdateEntry(const FrameSetMap::Entry& entry);

    /**
     * @brief Updates an existing entry entry with new detected boards. Append if not present.
     * @param boards The new detected boards.
     */
    void UpdateEntries(const std::map<FrameSetMap::Id, std::shared_ptr<DetectionFrameSetResult>>& boards);

    /**
     * @brief Updates an existing board entry with new calibrated board. Append if not present.
     * @param evalCalibBoard The new calibrated board data to apply.
     */
    void UpdateEntry(const EvaluatedCalibratedFrameSetEntry& evalFrameSet);

    /**
     * @brief Updates an existing board entry with new calibrated frame-sets. Append if not present.
     * @param evalFrameSets The new calibrated frame-sets.
     */
    void UpdateEntries(const std::vector<EvaluatedCalibratedFrameSetEntry>& evalFrameSets);

    // Updates the UI with the latest results from processed plugins.
    void UpdatePluginResults(const std::vector<std::shared_ptr<PluginResult>>& pluginResults);

    //
    void UpdateAllImageDisplay(const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detSet);

    //
    void UpdateCalibration(const MultiCameraCalibrationResult& calibrationResult);

    //
    void ClearCalibration();

    //
    void ClearAllDisplay();

    //
    BoardRenderer::DrawOptions getDrawOptions() const;


    //-----------------------------------------------------------------------------
    // View events
    //-----------------------------------------------------------------------------
    
    // Select entry
    void SelectEntry(const DatasetEntryEvent& event);
    void OnSelectEntry(const DatasetEntryEvent& event);

    // Set active Board
    void SetActiveEntry(const DatasetEntryEvent& event);
    void OnSetActiveEntry(const DatasetEntryEvent& event);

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
    void DrawOptionsChanged();
    void OnDrawOptionChanged(wxCommandEvent& event);


    //
    void DoView3DRig(std::optional<MultiCameraCalibrationResult> calibrationResult);
    void View3DRig(const wxCommandEvent& event);
    void OnView3DRig(wxCommandEvent& event);

    //-----------------------------------------------------------------------------
    // Model messages
    //-----------------------------------------------------------------------------

    void rigCalibration(const MessageTaskP<MultiCameraCalibrationResult>& msg);
    void onRigCalibration(const MessageTaskP<MultiCameraCalibrationResult>& msg);

    void frameSetReevaluated(const MessageP<std::vector<EvaluatedCalibratedFrameSetEntry>>& msg);
    void onFrameSetReevaluated(const MessageP<std::vector<EvaluatedCalibratedFrameSetEntry>>& msg);

    void rigReevaluated(const MessageP<EvaluatedCalibratedRig>& msg);
    void onRigReevaluated(const MessageP<EvaluatedCalibratedRig>& msg);

private:
    // The data source and business logic.
    std::shared_ptr<MultiCameraCalibrationModel> model_;

    // The UI panel.
    MultiCameraCalibrationOperation* view_;

    // Configuration.
    std::shared_ptr<CalibrationOperationSettings> settings_;

    //
	std::unique_ptr<MultiCameraCalibrationOperationUtility> utility_;

    //
    std::unique_ptr<EvaluationController> evaluationController_;

    //
    std::unique_ptr<PluginRenderer> pluginRenderer_;
};
