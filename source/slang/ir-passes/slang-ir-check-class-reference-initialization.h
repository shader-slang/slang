#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Report an error wherever a class reference could be observed before it is assigned. A
/// required class reference always refers to an object and an optional one is `none` or refers
/// to an object, while storage that was never assigned holds neither, so we require the
/// following on every control-flow path:
///
/// - A constructor initializes each field marked with `HoldsClassReferenceDecoration` before it
///   returns. Until that field is initialized, the constructor neither reads it nor uses the
///   value under construction in any other way, for example by passing `this` to a function.
/// - A function assigns each `out` parameter marked with `HoldsClassReferenceDecoration` before it
///   returns, and does not read the parameter before assigning it.
///
/// A field such as `Optional<Counter> spare;` passes without an explicit assignment, because
/// the default constructor of `Optional` gives it an initializer that every constructor runs;
/// `Optional<Counter> spares[2];` has no such initializer and needs one.
///
/// Lowering marks the fields and parameters, because the AST type of a field is needed to decide
/// whether it holds a class reference (`getHeldClassReferenceKind`).
void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
