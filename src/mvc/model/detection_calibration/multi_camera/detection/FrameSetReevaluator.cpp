#include "FrameSetReevaluator.hpp"


FrameSetReevaluator::FrameSetReevaluator(
    const std::shared_ptr<FrameSetRepository>& repository,
    const std::shared_ptr<const FrameSetAssembler>& assembler)
    : repository_(repository),
    assembler_(assembler)
{
}

FrameSetReevaluator::~FrameSetReevaluator() = default;

//////////////////////////////////////////////////////

TaskResult FrameSetReevaluator::reevaluateAll()
{
    return reevaluate([this](const std::shared_ptr<EvaluatedFrameSet>& s)
        {
            return assembler_->reEvaluate(s);
        });
}

TaskResult FrameSetReevaluator::reevaluateAll(const std::string& pluginId)
{
    return reevaluate([this, &pluginId](const std::shared_ptr<EvaluatedFrameSet>& s)
        {
            return assembler_->reEvaluate(s, pluginId);
        });
}

//////////////////////////////////////////////////////

TaskResult FrameSetReevaluator::reevaluate(const EvaluateFn& evaluate)
{
    return run([&](const CoalescingRunner::Interrupted& interrupted) -> TaskResult
    {
        for (const auto& [_, evalSet] : repository_->info().getAll())
        {
            if (interrupted())
                break;

            repository_->update(evaluate(evalSet));   // false => removed meanwhile
        }

        return true;
    });
}
