#pragma once
#include "DetectionViewModeBase.hpp"
#include <unordered_map>


// Forward declarations
class DetectionResult;


/**
 * @brief Behaviour of the detection operation view while ONE camera is displayed.
 */
class MultiCameraDetectionViewMode : public DetectionViewModeBase
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    explicit MultiCameraDetectionViewMode(
        Context ctx,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~MultiCameraDetectionViewMode() = default;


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
        EvaluatedFrameSetMap::Id id,
        const std::shared_ptr<EvaluatedFrameSet>& evalSet
    );

    void UpdateAllImageDisplay(const std::unordered_map<wxString, wxImage>& images);

    void UpdateAllImageDisplay(const std::unordered_map<std::string, std::shared_ptr<DetectionResult>>& detSet);

    std::optional<std::unordered_map<std::string, CvImage>> getCurrentSet() const;

    void updateFovCoveragePlugin(const std::shared_ptr<EvaluatedFrameSetSequence>& evaluatedSequence) const;
};