#pragma once
#include <object_registry/BidirectionalObjectRegistry.hpp>
#include <frame_set/FrameSet.hpp>
#include "frame_set/EvaluatedFrameSet.hpp"


/**
 * @brief Specialization of BidirectionalObjectRegistry for EvaluatedFrameSet objects.
 *
 * Maps EvaluatedFrameSet objects using:
 * 
 * - Id: Internal registry index.
 * 
 * - ExternalId: The unique Id defined within FrameSetMetadata::Id.
 */
using EvaluatedFrameSetMap = BidirectionalObjectRegistry<std::shared_ptr<EvaluatedFrameSet>, FrameSetMetadata::Id>;