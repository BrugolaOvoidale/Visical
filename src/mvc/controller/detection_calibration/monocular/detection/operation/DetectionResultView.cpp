#include "DetectionResultView.hpp"
#include <mvc/model/detection_calibration/monocular/detection/operation/board_sequence/EvaluatedBoardSequence.hpp>


DetectionResultView::DetectionResultView(
    const DetectionMap::Entry& boardRes,
    const wxImage& boardConvImage)
    : boardRes_(boardRes),
    boardConvImage_(boardConvImage)
{
}

////////////////////////////////////////////////////////

const DetectionMap::Entry& DetectionResultView::boardResultEntry() const
{
    return boardRes_;
}

const wxImage& DetectionResultView::wxBoardImage() const
{
    return boardConvImage_;
}
