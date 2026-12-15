#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

// Legalize 0-sized arrays to `void` types and fold reads and writes through undefined values.
void legalizeEmptyArray(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
