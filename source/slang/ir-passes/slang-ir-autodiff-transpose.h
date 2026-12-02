// slang-ir-autodiff-transpose.h
#pragma once
#include "slang-ir-autodiff.h"
#include "slang/ir/slang-ir-insts.h"
#include "slang/ir/slang-ir.h"

namespace Slang
{
void transposeDiffBlocksInFunc(
    AutoDiffSharedContext* sharedContext,
    IRFunc* propagateFunc,
    IRFuncType* primalFuncType);
} // namespace Slang
