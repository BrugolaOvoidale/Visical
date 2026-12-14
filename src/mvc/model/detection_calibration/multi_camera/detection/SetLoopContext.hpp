#pragma once
#include <mvc/model/detection_calibration/monocular/detection/operation/DetectionSession.hpp>
#include "CurrentFrameSet.hpp"
#include "DetectorPool.hpp"
#include "FrameSetAssembler.hpp"
#include "FrameSetCollector.hpp"
#include "FrameSetRepository.hpp"
#include "FrameSetSequenceService.hpp"
#include "IMultiCameraEvents.hpp"


/** @brief Everything both acquisition loops (images / live) work with. */
struct SetLoopContext
{
    std::shared_ptr<DetectionSession> session;
    std::shared_ptr<DetectorPool> detectors;
    std::shared_ptr<FrameSetCollector> collector;
    std::shared_ptr<const FrameSetAssembler> assembler;
    std::shared_ptr<FrameSetRepository> repository;
    std::shared_ptr<FrameSetSequenceService> sequence;
    std::shared_ptr <CurrentFrameSet> currentFrameSet;
    std::shared_ptr<IMultiCameraEvents> events;
    TaskPoster post;
};
