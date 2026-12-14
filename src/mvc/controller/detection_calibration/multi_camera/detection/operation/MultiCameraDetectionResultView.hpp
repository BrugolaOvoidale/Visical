#pragma once
#include <mvc/model/detection_calibration/multi_camera/detection/EvaluatedFrameSetMap.hpp>
#include <wx/image.h>


/**
 * @brief A container for visualizing the detection results of a frame-set.
 *
 * This class couples the raw detection data with wxImage-s formatted
 * for display in the UI.
 */
class MultiCameraDetectionResultView
{
public:
    /**
     * @brief Constructs a view for a frame-set result.
     * @param frameSetRes The raw detection data entry.
     * @param frameSetConvImages The processed wxImage-s ready for rendering.
     */
    MultiCameraDetectionResultView(
        const EvaluatedFrameSetMap::Entry& frameSetRes,
        std::unordered_map<wxString, wxImage> frameSetConvImages
    );

    ~MultiCameraDetectionResultView() = default;

    /** @brief Gets the detection entry.*/
    const EvaluatedFrameSetMap::Entry& frameSetResult() const;

    /** @brief Gets the UI-ready image of the board. */
    const std::unordered_map<wxString, wxImage>& wxFrameSetImages() const;

private:
    // Copy of the detection data.
    EvaluatedFrameSetMap::Entry frameSetRes_;

    // The displayable bitmap.
    std::unordered_map<wxString, wxImage> frameSetConvImages_;
};
