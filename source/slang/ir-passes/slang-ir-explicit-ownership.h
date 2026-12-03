// slang-ir-explicit-ownership.h
#pragma once

namespace Slang
{
struct IRModule;

/// Make the reference counting of class instances in `module` explicit.
///
/// Before this pass, a class-typed value is an ordinary value, and copying or dropping it has no
/// visible effect in the IR. After it, every reference that a value or a memory location holds is
/// counted by explicit `retain` and `release` instructions, and every class type carries an
/// `ObjectDestroyFunctionDecoration` naming a generated function that releases the fields of an
/// instance and frees it with `freeObject`.
///
/// The pass follows these conventions:
/// * A function borrows its parameters: the caller keeps them alive, and the callee neither
///   retains nor releases them unless it stores, returns, or otherwise keeps one.
/// * A function returns an owned reference, which the caller must release.
/// * A memory location of a reference-holding type always holds owned references or null.
///   Variables start out null, a store releases the value it overwrites, and a variable releases
///   its contents when its address is no longer used.
/// * Every other SSA value holds one owned reference. The pass releases it after its last use,
///   or hands it to its last consumer (a store, a return, a branch argument, or a constructed
///   aggregate) instead.
///
/// The pass handles both SSA values passed through block parameters and values passed through
/// variables, so it can run before or after `eliminatePhis`. A target runs it after every pass
/// that creates, duplicates, or moves class values, because such a pass could move a read from an
/// object past the release that frees it.
void insertExplicitOwnership(IRModule* module);

} // namespace Slang
