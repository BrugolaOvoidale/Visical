#include "MultiCameraDetectionResultView.hpp"


MultiCameraDetectionResultView::MultiCameraDetectionResultView(
    const EvaluatedFrameSetMap::Entry& frameSetRes,
    std::unordered_map<wxString, wxImage> frameSetConvImages)
    : frameSetRes_(frameSetRes),
    frameSetConvImages_(std::move(frameSetConvImages))
{
}

////////////////////////////////////////////////////////

const EvaluatedFrameSetMap::Entry& MultiCameraDetectionResultView::frameSetResult() const
{
    return frameSetRes_;
}

const std::unordered_map<wxString, wxImage>& MultiCameraDetectionResultView::wxFrameSetImages() const
{
    return frameSetConvImages_;
}
