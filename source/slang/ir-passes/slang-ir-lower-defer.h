// slang-ir-lower-defer.h
#pragma once

#include "slang/ir/slang-ir.h"

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Lower the `defer` statements.
///
/// Copies the body of each `defer` before every exit of the scope of the
/// statement that comes after the statement, and replaces each `IRDefer` by a
/// branch to the code after the statement.
void lowerDefer(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
