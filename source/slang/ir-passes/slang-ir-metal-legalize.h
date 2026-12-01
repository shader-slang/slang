#pragma once

#include "slang/ir/slang-ir.h"

namespace Slang
{
class DiagnosticSink;
class TargetProgram;

void legalizeIRForMetal(IRModule* module, TargetProgram* targetProgram, DiagnosticSink* sink);
void specializeAddressSpaceForMetal(IRModule* module, DiagnosticSink* sink = nullptr);

} // namespace Slang
