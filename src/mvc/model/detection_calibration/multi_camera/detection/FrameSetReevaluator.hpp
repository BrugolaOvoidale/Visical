#pragma once
#include <coalescing_runner/CoalescingRunner.hpp>
#include "FrameSetAssembler.hpp"
#include "FrameSetRepository.hpp"

/** @brief Re-evaluates every stored frame set (all checks, or a single one). */
class FrameSetReevaluator : public CoalescingRunner
{
public:
    //-----------------------------------------------------------------------------
    // Constructor/Destructor
    //-----------------------------------------------------------------------------

    FrameSetReevaluator(
        const std::shared_ptr<FrameSetRepository>& repository,
        const std::shared_ptr<const FrameSetAssembler>& assembler
    );

    ~FrameSetReevaluator();


    //-----------------------------------------------------------------------------
    // Class operators
    //-----------------------------------------------------------------------------

    TaskResult reevaluateAll();

    TaskResult reevaluateAll(const std::string& pluginId);

private:
    using EvaluateFn = std::function<std::shared_ptr<EvaluatedFrameSet>(const std::shared_ptr<EvaluatedFrameSet>&)>;

    TaskResult reevaluate(const EvaluateFn& evaluate);

private:
    std::shared_ptr<FrameSetRepository> repository_;

    std::shared_ptr<const FrameSetAssembler> assembler_;
};
