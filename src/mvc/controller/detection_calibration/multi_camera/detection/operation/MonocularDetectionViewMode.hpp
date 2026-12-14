#pragma once
#include "DetectionViewModeBase.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionMap.hpp>


/**
 * @brief Behaviour of the detection operation view while ONE camera is displayed.
 */
class MonocularDetectionViewMode : public DetectionViewModeBase
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit MonocularDetectionViewMode(
        Context ctx,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MonocularDetectionViewMode() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    bool ListensToPerCameraSequences() const override;

    void RefreshUI() override;

    void OnUiTick(const MultiCameraDetectionOperationUtility::Mail& mail) override;

    void UpdateEntry(const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet) override;

    void SelectEntry(std::uint32_t mapId) override;

    void RemoveEntry(std::uint32_t mapId) override;

    void RemoveAllEntries() override;

    void ClearSessionView() override;

    void ShowPerEntryDebugResult(const wxCommandEvent& event) override;

    void ShowPerSequenceDebugResult(const wxCommandEvent& event) override;

    void RedrawBoards(const std::shared_ptr<EvaluatedFrameSet>& frameSet) override;

private:
    void UpdateBoard(
        DetectionMap::Id id,
        const std::shared_ptr<DetectionResult>& boardRes
    );

    std::optional<CvImage> getCurrentImage() const;

    void updateFovCoveragePlugin(const std::shared_ptr<EvaluatedBoardSequence>& evaluatedSequence) const;
};