// slang-ir-explicit-ownership.h
#pragma once

namespace Slang
{
struct IRInst;
struct IRModule;
struct IRType;

/// Make the reference counting of class instances in `module` explicit.
///
/// Before this pass, a class-typed value is an ordinary value, and copying or dropping it has no
/// visible effect in the IR. After it, every reference that a value or a memory location holds is
/// counted by explicit `retain` and `release` instructions, and the destroy function of each class
/// (see `ObjectDestroyFunctionDecoration`) releases the fields of an instance before it frees the
/// instance with `freeObject`.
///
/// The pass follows these conventions:
/// * A function borrows its parameters: the caller keeps them alive, and the callee neither
///   retains nor releases them unless it stores, returns, or otherwise keeps one.
/// * A function returns an owned reference, which the caller must release.
/// * A memory location of a reference-holding type always holds owned references or null. A
///   store releases the value it overwrites, and a variable releases its contents when its
///   address is no longer used. The fields of an object are released when the object is freed.
/// * An undefined value (`Poison` or `LoadFromUninitializedMemory`) of a reference-holding type
///   is all-zero, so it holds no references and is safe to retain and to release. A variable
///   that may be read before its first store is set to such a value where it is declared. A
///   back end emits an undefined value of such a type as zero, and a later pass keeps a store
///   of one; see `isUndefinedValueWithArbitraryContents`.
/// * Every other SSA value holds one owned reference. The pass releases it after its last use,
///   or hands it to its last consumer (a store, a return, a branch argument, or a constructed
///   aggregate) instead. A branch argument hands its reference to the parameter of the target
///   block, so a value that flows through a block parameter is not counted again.
/// * A `get_field`, `get_element` or `getTupleElement` of an SSA aggregate that is only read
///   borrows from the aggregate, which stays alive until the last use of the projection.
///
/// A `retain` or `release` that the pass emits applies to a value of any reference-holding type,
/// and stands for every reference the value holds. `expandAggregateOps` replaces the ones on
/// aggregates with instructions on the references themselves.
///
/// A target runs the pass on SSA form, after every pass that creates or duplicates class values
/// and before `eliminatePhis`. Every later pass has to keep two properties of the result: a
/// reference-holding value is not used after the `release` that ends its lifetime, and a copy of
/// a reference-holding value that is not counted replaces the original instead of adding to it,
/// as the store and load that `eliminatePhis` makes of a branch argument do.
void insertExplicitOwnership(IRModule* module);

/// Return whether a value of `type` holds at least one counted reference, either because it is
/// a reference to a class instance or because it is an aggregate with a reference-holding
/// element. For example, `struct Holder { Node node; int count; }` holds one reference, and
/// `Node[4]` holds four.
bool holdsCountedReferences(IRType* type);

/// Return whether a value of `type` holds at least one reference to a COM interface, either
/// because it is such a reference or because it is an aggregate with an element that holds one.
///
/// `insertExplicitOwnership` does not count COM references. The C++ back end holds each of them
/// in a `ComPtr`, which releases its reference when it is assigned another one, so overwriting a
/// value of such a type can lower the count of an object without a `release` in the IR.
bool holdsComReferences(IRType* type);

/// Return whether `value` is an undefined value (`Poison` or `LoadFromUninitializedMemory`) whose
/// contents nothing depends on, so that a pass may leave out a store of it.
///
/// An undefined value of a type that holds counted references is not such a value: it is
/// all-zero by convention, and the releases that `insertExplicitOwnership` inserts depend on
/// that. Consider:
///
///     Node last;
///     for (int i = 0; i < count; i++)
///         last = makeChain(i);
///
/// The block parameter that stands for `last` in the loop receives an undefined value on entry,
/// and the loop releases the parameter when it assigns the next chain. The release is safe only
/// if the variable that `eliminatePhis` makes of the parameter really is null on entry, so the
/// store of the undefined value into that variable must stay.
bool isUndefinedValueWithArbitraryContents(IRInst* value);

} // namespace Slang
