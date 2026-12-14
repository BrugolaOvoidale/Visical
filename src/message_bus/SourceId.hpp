#pragma once
#include <strong_id/StrongId.hpp>


struct SourceIdTag {};

/** * @brief Identifies the origin of a message. */
using SourceId = StrongId<SourceIdTag>;
