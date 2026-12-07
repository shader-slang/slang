#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Report an error wherever a class reference could be observed before it is assigned. A class
/// reference is never null, so we require the following on every control-flow path:
///
/// - A constructor initializes each field marked with `HoldsClassReferenceDecoration` before it
///   returns. Until that field is initialized, the constructor neither reads it nor uses the
///   value under construction in any other way, for example by passing `this` to a function.
/// - A function assigns each `out` parameter marked with `HoldsClassReferenceDecoration` before it
///   returns, and does not read the parameter before assigning it.
///
/// Lowering marks the fields and parameters, because the AST type of a field is needed to decide
/// whether it holds a class reference (`doesTypeHoldClassReference`).
void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
