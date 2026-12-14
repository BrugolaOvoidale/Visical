#pragma once
#include "FrameSetMap.hpp"
#include "calibrated_frame_set/EvaluatedCalibratedFrameSet.hpp"


/**
 * @brief A container associating a FrameSetMap Id with its corresponding evaluation results.
 *
 * This class acts as a link between the registry system (FrameSetMap) and the
 * physical calibration analysis results (EvaluatedCalibratedFrameSet).
 */
class EvaluatedCalibratedFrameSetEntry
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    /**
     * @brief Constructs an entry with a specific Id and its associated evaluation data.
     * @param mapId The unique identifier from the FrameSetMap registry.
     * @param evalCalibFrameSet The evaluation results for the calibrated frame-set.
     */
    EvaluatedCalibratedFrameSetEntry(
        FrameSetMap::Id mapId,
        EvaluatedCalibratedFrameSet evalCalibFrameSet
    );

    ~EvaluatedCalibratedFrameSetEntry() = default;


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    /** @brief Returns the ID of the board in the map. */
    FrameSetMap::Id mapId() const;

    /** @brief Returns a constant reference to the evaluation results. */
    const EvaluatedCalibratedFrameSet& frameSet() const;

private:
    // Unique identifier for the board.
    FrameSetMap::Id mapId_;

    // Associated calibration evaluation data.
    EvaluatedCalibratedFrameSet evalCalibFrameSet_;
};