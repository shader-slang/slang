// slang-ir-autodiff-unzip.h
#pragma once

#include "slang-ir-autodiff-fwd.h"
#include "slang-ir-autodiff-primal-hoist.h"
#include "slang-ir-autodiff-region.h"
#include "slang-ir-autodiff.h"
#include "slang-ir-ssa.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir-validate.h"
#include "slang/ir/slang-ir.h"
#include "slang/slang-compiler.h"

namespace Slang
{
void unzipDiffInsts(AutoDiffSharedContext* context, DiagnosticSink* sink, IRFunc* func);

IRFunc* splitApplyAndPropFuncs(
    AutoDiffSharedContext* autodiffContext,
    IRFunc* func,
    IRFunc* originalFunc,
    HoistedPrimalsInfo* primalsInfo,
    IRInst*& intermediateType,
    IRInst*& minimalIntermediateType,
    IRFunc*& rematFunc,
    UnownedStringSlice intermediateTypeName = UnownedStringSlice());

} // namespace Slang
