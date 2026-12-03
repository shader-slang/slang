// slang-ir-explicit-ownership.h
#pragma once

namespace Slang
{
struct IRModule;
struct IRType;

/// Make the reference counting of class instances in `module` explicit.
///
/// Before this pass, a class-typed value is an ordinary value, and copying or dropping it has no
/// visible effect in the IR. After it, every reference that a value or a memory location holds is
/// counted by explicit `retain` and `release` instructions, and the destroy function that the
/// front end generated for each class (see `ObjectDestroyFunctionDecoration`) releases the fields
/// of an instance before it frees the instance with `freeObject`.
///
/// The pass follows these conventions:
/// * A function borrows its parameters: the caller keeps them alive, and the callee neither
///   retains nor releases them unless it stores, returns, or otherwise keeps one.
/// * A function returns an owned reference, which the caller must release.
/// * A memory location of a reference-holding type always holds owned references or null.
///   Variables start out null, a store releases the value it overwrites, and a variable releases
///   its contents when its address is no longer used. The fields of an object are released when
///   the object is freed.
/// * Every other SSA value holds one owned reference. The pass releases it after its last use,
///   or hands it to its last consumer (a store, a return, a branch argument, or a constructed
///   aggregate) instead. A branch argument hands its reference to the parameter of the target
///   block, so a value that flows through a block parameter is not counted again.
/// * A `get_field`, `get_element` or `getTupleElement` of an SSA aggregate that is only read
///   borrows from the aggregate, which stays alive until the last use of the projection.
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

/// Remove the link from every class in `module` to its destroy function, so that the functions
/// become dead code.
///
/// A destroy function runs when the last reference to an object is released. A target that does
/// not count references never releases an object, and its emitter has no meaning for the
/// `freeObject` in the function.
void removeObjectDestroyFunctions(IRModule* module);

} // namespace Slang
