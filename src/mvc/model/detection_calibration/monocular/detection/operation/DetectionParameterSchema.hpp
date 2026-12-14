#pragma once
#include <memory>
#include <vector>
#include <parameter/ParameterUtils.hpp>

/** @brief Declares every parameter exposed by the detection step (model + all pattern families). */
std::vector<std::shared_ptr<ParameterInfo>> collectDetectionParameterInfos();
