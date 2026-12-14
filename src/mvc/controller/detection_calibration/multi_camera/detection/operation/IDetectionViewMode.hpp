#pragma once
#include "MultiCameraDetectionOperationUtility.hpp"


// Forward declarations
class DatasetEntryEvent;
class wxCommandEvent;


/**
 * Strategy interface: how the "detection operation" view behaves for one display mode
 * (single camera shown vs all cameras shown).
 *
 * The controller owns the instances and picks one through 'mode()'
 */
class IDetectionViewMode
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    IDetectionViewMode() = default;

    virtual ~IDetectionViewMode() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /**
     * @brief Indicates whether this mode requires per-camera sequence
     * reevaluation updates from the selected camera's detector.
     * @return True if per-camera sequence updates are needed.
     */
    virtual bool ListensToPerCameraSequences() const = 0;

    /** @brief Rebuilds dataset entries, plugin results, and displays from the model. */
    virtual void RefreshUI() = 0;

    /**
     * @brief Processes a single UI timer tick mail message.
     * @param mail Queued UI update message to consume.
     */
    virtual void OnUiTick(const MultiCameraDetectionOperationUtility::Mail& mail) = 0;

    /**
     * @brief Updates the view with a newly evaluated frame set.
     * @param evaluatedSet Evaluated frame set data.
     */
    virtual void UpdateEntry(const std::shared_ptr<EvaluatedFrameSet>& evaluatedSet) = 0;

    /**
     * @brief Selects the entry matching the given map ID.
     * @param mapId Identifier of the entry to select.
     */
    virtual void SelectEntry(std::uint32_t mapId) = 0;

    /**
     * @brief Removes a single entry by map ID.
     * @param mapId Identifier of the entry to remove.
     */
    virtual void RemoveEntry(std::uint32_t mapId) = 0;

    /** @brief Removes all entries from the view. */
    virtual void RemoveAllEntries() = 0;

    /** @brief Clears the current session display state. */
    virtual void ClearSessionView() = 0;

    /**
     * @brief Handles a command event to show debug details for an entry.
     * @param event Triggering wxWidgets command event.
     */
    virtual void ShowPerEntryDebugResult(const wxCommandEvent& event) = 0;

    /**
     * @brief Handles a command event to show debug details for a sequence.
     * @param event Triggering wxWidgets command event.
     */
    virtual void ShowPerSequenceDebugResult(const wxCommandEvent& event) = 0;

    /**
     * @brief Redraws detected boards for a frame set using current display options.
     * @param frameSet Evaluated frame set whose boards should be drawn.
     */
    virtual void RedrawBoards(const std::shared_ptr<EvaluatedFrameSet>& frameSet) = 0;
};