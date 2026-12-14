#pragma once
#include <async_worker/AsyncWorker.hpp>
#include <parameter/ParameterOwner.hpp>
#include "../DatasetEvaluationEngine.hpp"
#include "../../BaseModel.hpp"


class CalibrationStageModel :   public BaseModel,
                                public AsyncWorker,
                                public DatasetEvaluationEngine,
                                public ParameterOwner
{
public:
    CalibrationStageModel(
        std::shared_ptr<IEvaluator> entryEvaluator,
        std::shared_ptr<IEvaluator> sequenceEvaluator,
        const std::shared_ptr<Logger>& logger = nullptr
    );

    ~CalibrationStageModel() = default;
};