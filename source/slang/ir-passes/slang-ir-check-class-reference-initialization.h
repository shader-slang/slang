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
/// - A constructor initializes each field that holds a class reference before it returns. Until
///   that field is initialized, the constructor neither reads it nor uses the value under
///   construction in any other way, for example by passing `this` to a function.
/// - A function assigns each `out` parameter that holds a class reference before it returns, and
///   does not read the parameter before assigning it.
/// - A function assigns each local variable that holds a class reference before it reads the
///   variable.
///
/// Storage of a struct type can be assigned one field at a time, so `s.counter = new Counter();`
/// assigns an `out S s` whose only class reference is `counter`. An array is assigned as a whole:
/// writing its elements one at a time does not count as initializing it (E41044).
///
/// A field such as `Optional<Counter> spare;` passes without an explicit assignment, because
/// the default constructor of `Optional` gives it an initializer that every constructor runs;
/// `Optional<Counter> spares[2];` has no such initializer and needs one.
///
/// Lowering marks the fields, parameters and variables, because the AST type of the storage is
/// needed to decide whether it holds a class reference (`getHeldClassReferenceKind`). There are
/// two marks:
///
/// - `HoldsClassReferenceDecoration` is for storage that holds a class reference whatever the
///   type arguments are, such as `Counter counter;`. A violation of the rules in such storage is
///   reported here.
/// - `MayHoldClassReferenceDecoration` is for storage of a type that holds a class reference only
///   for some type arguments, such as `T item;` in a generic. Existing generic code leaves such
///   storage unassigned, which is harmless when `T` is `float`, so a violation in it is recorded
///   as a `DeferredClassReferenceCheck` in front of the instruction that commits it and
///   reported by `checkSpecializedClassReferenceInitialization`.
///
/// `module` must be the IR right after lowering, before SSA construction turns local variables
/// into values.
void checkClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

/// Report an error wherever specialized code could observe a class reference before it is
/// assigned, in storage whose type depends on a type parameter. Consider:
///
///     T pick<T>(bool flag, T a)
///     {
///         T result;
///         if (flag)
///             result = a;
///         return result;
///     }
///     ...
///     Counter counter = pick<Counter>(false, other);
///
/// Semantic checking requires an initializer for a variable whose type it can see holds a class
/// reference, and `T` is not such a type, so `pick<Counter>(false, other)` would return a
/// reference that was never assigned. This function runs once the type arguments are known, and
/// reports two things:
///
/// - Each violation that `checkClassReferenceInitialization` recorded for the generic, if the
///   storage it is about holds a class reference in this specialization and the instruction
///   that commits the violation is still reachable. `pick<Counter>` is reported (E41046), and
///   `pick<float>` is not.
/// - Each use of a default-constructed value that holds a required class reference (E41045),
///   such as `T value = {};` with `T` a class, or an element that an initializer list omits. A
///   class reference has no default value, because only `new` creates the object it refers to.
///
/// `module` must be specialized and must still have its `Optional` types, which tell an optional
/// reference from a required one. A type parameter that is bound only at run time, as in dynamic
/// dispatch through an interface, stays unchecked.
void checkSpecializedClassReferenceInitialization(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
