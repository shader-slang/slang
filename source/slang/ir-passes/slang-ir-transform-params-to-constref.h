// source\slang\slang-ir-transform-params-to-constref.h
#pragma once

#include "slang/ir/slang-ir.h"

namespace Slang
{
class DiagnosticSink;

// Transform by-value aggregate `in` parameters of ordinary (non-entry-point) functions into
// `borrow in` parameters, so that callers pass an address instead of a copy of the value.
//
// On CUDA targets (determined from `targetReq`), an entry point's uniform parameters of those types
// are also passed to such callees by address. The emitted kernel still declares them by value.
SlangResult transformByValueParamsToBorrows(
    IRModule* module,
    TargetRequest* targetReq,
    DiagnosticSink* sink);

SlangResult translateEntryPointInParamToBorrow(IRModule* module, DiagnosticSink* sink);

// Transform the by-value aggregate `in` parameters of the functions that native code calls
// (`isNativeBoundaryFunc`) into `borrow in` parameters, under the same conditions as
// `transformByValueParamsToBorrows`.
//
// A target that does not run `transformByValueParamsToBorrows` runs this pass to give native
// code the signatures that the other host targets give it: host C++ declares
// `export __extern_cpp float f(S s)` as `float f(S* s)`.
SlangResult transformByValueParamsOfNativeBoundaryFuncsToBorrows(
    IRModule* module,
    DiagnosticSink* sink);

} // namespace Slang
