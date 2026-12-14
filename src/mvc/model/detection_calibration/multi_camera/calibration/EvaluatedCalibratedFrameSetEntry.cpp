#include "EvaluatedCalibratedFrameSetEntry.hpp"


EvaluatedCalibratedFrameSetEntry::EvaluatedCalibratedFrameSetEntry(
    FrameSetMap::Id mapId,
    EvaluatedCalibratedFrameSet evalCalibFrameSet)
    : mapId_(mapId),
    evalCalibFrameSet_(std::move(evalCalibFrameSet))
{
}

//////////////////////////////////////////////////

FrameSetMap::Id EvaluatedCalibratedFrameSetEntry::mapId() const
{
    return mapId_;
}

const EvaluatedCalibratedFrameSet& EvaluatedCalibratedFrameSetEntry::frameSet() const
{
    return evalCalibFrameSet_;
}