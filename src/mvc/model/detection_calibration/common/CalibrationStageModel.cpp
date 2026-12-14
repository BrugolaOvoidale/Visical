#include "CalibrationStageModel.hpp"

CalibrationStageModel::CalibrationStageModel(
	std::shared_ptr<IEvaluator> entryEvaluator,
	std::shared_ptr<IEvaluator> sequenceEvaluator,
	const std::shared_ptr<Logger>& logger)
	: BaseModel(logger),
	DatasetEvaluationEngine(
		std::move(entryEvaluator),
		std::move(sequenceEvaluator))
{
}
