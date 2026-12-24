#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Report an error for every specialization constant whose default value is not a literal.
/// The targets that represent a specialization constant as a SPIR-V one call this function once
/// the default values are folded: SPIR-V in `legalizeIRForSPIRV`, and GLSL when the emitter starts.
void checkSpecializationConstantDefaultValues(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
