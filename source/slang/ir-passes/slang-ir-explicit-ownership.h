// slang-ir-explicit-ownership.h
//
// # Ownership rules for counted references
//
// A class value is a reference to a heap object that lives until its last reference is gone.
// Before `insertExplicitOwnership` runs, a class-typed value is an ordinary value, and copying
// or dropping it has no visible effect in the IR. Afterward, every reference that a value or a
// memory location holds is counted by explicit `retain` and `release` instructions, and the
// destroy function of each class (see `ObjectDestroyFunctionDecoration`) releases the fields of
// an instance before it frees the instance with `freeObject`. The rules below apply to every
// reference-holding type: a class reference, or an aggregate (struct, array, tuple) with a
// reference-holding element.
//
// ## Three states of a reference
//
// * Borrowed: the value reads a reference that something else keeps alive, and does not give
//   it up. A parameter of a function is borrowed from the caller. A `get_field`, `get_element`
//   or `getTupleElement` of an SSA aggregate whose uses all borrow it is borrowed from the
//   aggregate, which stays alive until the last use of the projection.
// * Owned: the value holds a reference of its own, which has to be given up exactly once on
//   every path. The result of a call, of `allocObj`, of an aggregate constructor, and every
//   block parameter other than a function parameter is owned. A value read out of memory or
//   out of another value, such as a `load`, is retained right where it is produced, which
//   makes it owned too.
// * Transferred: a use takes over the reference its operand holds. The transferring uses are
//   the value operand of a `store`, a `return`, an operand of `makeStruct`, `makeArray`,
//   `makeTuple` or `updateElement`, and an argument of an `unconditionalBranch` or `loop`, which
//   hands the reference to the parameter of the target block. Every other use borrows. The
//   implementation calls a transferring use a consuming one (`OperandOwnership::Consume`).
//
// ## Conventions and invariants
//
// * A function borrows its parameters: the caller keeps them alive, and the callee neither
//   retains nor releases them unless it transfers one.
// * A function returns an owned reference, which the caller releases.
// * A memory location of a reference-holding type always holds owned references or null. A
//   store releases the value it overwrites, a variable releases its contents when its address
//   is no longer used, and the fields of an object are released when the object is freed.
// * An undefined value (`Poison` or `LoadFromUninitializedMemory`) of a reference-holding type
//   is all-zero, so it holds no references and is safe to retain and to release. A variable
//   that may be read before its first store is set to such a value where it is declared. A
//   back end emits an undefined value of such a type as zero, and a later pass keeps a store
//   of one; see `isUndefinedValueWithArbitraryContents`.
//
// ## How the pass rewrites a function
//
// * A borrowed value gets a `retain` in front of every use that transfers it.
// * An owned value gets a `release` after its last use on every path, and a memory location a
//   `release` of its old contents when it is overwritten. If the last use of an owned value is
//   a transfer, the transfer takes over its reference and no `release` is emitted.
// * An owned value that some use transfers before its last use gets a `retain` in front of that
//   use, so that the transfer does not consume the reference the value still needs.
//
// A `retain` or `release` that the pass emits applies to a value of any reference-holding type,
// and stands for every reference the value holds. `expandAggregateOps` replaces the ones on
// aggregates with instructions on the references themselves.
//
// A target runs the pass on SSA form, after every pass that creates or duplicates class values
// and before `eliminatePhis`. Every later pass has to keep two properties of the result: a
// reference-holding value is not used after the `release` that ends its lifetime, and a copy of
// a reference-holding value that is not counted replaces the original instead of adding to it,
// as the store and load that `eliminatePhis` makes of a branch argument do.

#pragma once

#include "slang-ir-expand-aggregate-ops.h"

namespace Slang
{
struct IRInst;
struct IRModule;
struct IRType;

/// Add explicit `retain` and `release` instructions for every counted reference in `module`.
void insertExplicitOwnership(IRModule* module);

/// Return whether a value of `type` holds at least one counted reference, either because it is
/// a reference to a class instance or because it is an aggregate with a reference-holding
/// element. For example, `struct Holder { Node node; int count; }` holds one reference, and
/// `Node[4]` holds four.
bool holdsCountedReferences(IRType* type);

/// Describes `retain` and `release` to `expandAggregateOps`: both apply to every counted
/// reference that their operand holds, so each affects exactly the types for which
/// `holdsCountedReferences` is true.
struct CountedReferenceOpPolicy : ElementwiseOpPolicy
{
    bool isElementwiseOp(IROp op) const override;
    bool doesOpAffectType(IROp op, IRType* type) const override;
};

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
