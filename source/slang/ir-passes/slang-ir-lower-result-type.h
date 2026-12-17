// slang-ir-lower-result-type.h
#pragma once

#include "slang/ir/slang-ir.h"

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Lower each `IRResultType<T, E>` to a `struct` with a tag, a field of type `T` unless `T` is
/// `void`, and a field of type `E`.
void lowerResultType(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
