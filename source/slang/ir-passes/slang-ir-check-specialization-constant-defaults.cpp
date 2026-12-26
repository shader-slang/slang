#include "slang-ir-check-specialization-constant-defaults.h"

#include "slang/ir/slang-ir-insts.h"
#include "slang/slang-rich-diagnostics.h"

namespace Slang
{

void checkSpecializationConstantDefaultValues(IRModule* module, DiagnosticSink* sink)
{
    for (auto globalInst : module->getGlobalInsts())
    {
        auto param = as<IRGlobalParam>(globalInst);
        if (!param)
            continue;

        auto defaultValueDecoration = param->findDecoration<IRDefaultValueDecoration>();
        if (!defaultValueDecoration)
            continue;

        // `OpSpecConstant` holds its default value as a literal. A default value that did not
        // fold to a constant, such as `a ? 5 : 6` where `a` is another specialization constant,
        // has no encoding: an `OpSpecConstantOp` can compute it, but `SpecId` cannot decorate one.
        if (!as<IRConstant>(defaultValueDecoration->getOperand(0)))
        {
            sink->diagnose(
                Diagnostics::SpirvSpecializationConstantDefaultValueNotConstant{.param = param});
        }
    }
}

} // namespace Slang
