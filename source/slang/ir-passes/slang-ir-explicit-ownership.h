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
// ## Values and uses
//
// A reference-holding value is either borrowed or owned, and a use of it either borrows or
// acquires it.
//
// * A borrowed value reads references that something else keeps alive, and has no ownership of
//   its own. A parameter of a function is borrowed from the caller. The result of an instruction
//   that reads an existing reference, such as a `load` from memory or a `get_field` of an
//   aggregate, is borrowed from what it reads.
// * An owned value holds a reference of its own, which has to be released, or acquired by a
//   use, exactly once on every path. The result of a call, of `allocObj`, of an aggregate
//   constructor, and every block parameter other than a function parameter is owned.
// * An acquiring use keeps the references its operand holds: the value operand of a `store`, a
//   `return`, an operand of `makeStruct`, `makeArray`, `makeTuple` or `updateElement`, and an
//   argument of an `unconditionalBranch` or `loop`, which goes to the parameter of the target
//   block. The memory location, the caller, the new aggregate, or the block parameter then owns
//   one reference to each object. Every other use borrows its operand.
//
// ## Conventions and invariants
//
// * A function borrows its parameters: the caller keeps them alive, and the callee neither
//   retains nor releases them unless a use acquires one.
// * A function returns an owned reference, which the caller releases. The initializer of a
//   global variable returns the initial value in the same way, and the variable keeps it.
// * A memory location of a reference-holding type always holds owned references or null. A
//   store releases the value it overwrites, a variable releases its contents when its address
//   is no longer used, and the fields of an object are released when the object is freed.
// * A variable starts out holding null references, which the pass makes explicit. It stores a
//   value in which every reference is null into a local variable that may be read before its
//   first store, and it makes such a value the initializer of a global variable that has none.
// * No reference is left without a defined value after the pass, because a `release` of
//   arbitrary bits would write through a stray pointer. A reference has no defined value in an
//   undefined value (`Poison` or `LoadFromUninitializedMemory`), and none in a
//   `DefaultConstruct` either, because a class has no default value. The pass replaces each
//   such value of a reference-holding type, in a function and in the initializer of a global
//   variable, with a value whose references are null. A back end can therefore treat every
//   undefined value that it meets as having arbitrary contents.
// * A new object has all-zero fields, so its fields hold no references. The pass stores
//   nothing into the fields of the result of `allocObj`: allocating the object with a count of
//   one and with zeroed fields is the contract of that instruction, which every back end that
//   supports classes implements.
//
// ## How the pass rewrites a function
//
// * A borrowed value that is read out of memory or out of another value gets a `retain` right
//   after it, which makes it owned, because what it reads from can change or be released before
//   its last use. A `load` always gets one. A part of an SSA aggregate (`get_field`,
//   `get_element`, `getTupleElement`) gets one only if some use acquires it; otherwise it stays
//   borrowed from the aggregate, which cannot change and stays alive until the last use of the
//   part.
// * A value that stays borrowed gets a `retain` in front of every use that acquires it.
// * An owned value gets a `release` after its last use on every path, and a memory location a
//   `release` of its old contents when it is overwritten. If the last use of an owned value
//   acquires it, the value's own reference goes to that use and no `release` is emitted.
// * An owned value that some use acquires before its last use gets a `retain` in front of that
//   use, so that the value keeps a reference of its own until its last use.
//
// A `retain` or `release` that the pass emits applies to a value of any reference-holding type,
// and stands for every reference the value holds. `expandAggregateOps` replaces the ones on
// aggregates with instructions on the references themselves, in the order of the elements.
//
// ## Lifetimes of local variables
//
// A local variable that holds a class reference keeps the objects it refers to alive until it
// is assigned another value or goes out of scope, and the variables of a scope are released in
// the reverse order of their declarations. SSA construction turns most local variables into
// values, which the pass would release after their last use, so lowering marks the value of
// such a variable with `keepAliveUntilHere` at every exit of its scope and in front of every
// assignment to it. Lowering also marks a variable whose type is a generic parameter or an
// interface, because such a variable can hold a class reference once the code is specialized.
// The pass treats a marker as a use of its operand, and removes the markers when it is done.
//
// ## Lifetimes of temporaries
//
// The result of a call that no variable takes over is a temporary, which stays alive until the
// full expression that contains the call has been evaluated: in `useHandle(makeFile().handle)`
// the file is closed after `useHandle` has returned. This holds for every temporary of the
// full expression, also for one that an operand of `?:`, `&&` or `||` creates on one path
// only, and for the one that each element of the pattern of an `expand` creates. The
// temporaries of a full expression are released in the reverse order of their creation. The
// initial value of a global variable is a full expression as well, so its temporaries are
// released before the initializer returns.
//
// Lowering encloses the code of a full expression in a temp scope (`beginTempScope` and
// `endTempScope`) and holds each such result in the scope with `holdLifetimeInTempScope`.
// `materializeTempScopes` runs once the types are specialized and every `expand` is replaced
// by its elements. It gives each reference that a scope holds a local variable that is null
// until the hold stores into it, and marks the variable with `keepAliveUntilHere` where the
// scope ends, so the rules for local variables above cover temporaries as well.
//
// A program can tell when an object is destroyed only if destroying it runs code of the
// program: the deinitializer of its class, the destruction of another object whose class has
// one, or the release of a COM reference in a field (see `canReleaseRunUserCode`). The pass
// ignores a marker whose operand has no such type, so a value of any other type is still
// released after its last use.
//
// A target runs the pass on SSA form, after every pass that creates or duplicates class values
// and before `eliminatePhis`. Every later pass has to keep three properties of the result: a
// reference-holding value is not used after the `release` that ends its lifetime, a copy of a
// reference-holding value that is not counted replaces the original instead of adding to it, as
// the store and load that `eliminatePhis` makes of a branch argument do, and no reference
// without a defined value is introduced.

#pragma once

#include "core/slang-basic.h"
#include "slang-ir-expand-aggregate-ops.h"

namespace Slang
{
struct IRInst;
struct IRModule;
struct IRType;

/// Remembers the answers of `holdsCountedReferences`, `holdsComReferences` and
/// `canReleaseRunUserCode`, which the passes that work with counted references ask about the
/// same types for every instruction.
struct ExplicitOwnershipContext
{
    // An answer depends on the fields of the structs and classes that a type is made of, and on
    // whether the destroy function of a class runs a deinitializer. A context is therefore
    // valid for as long as no pass changes or removes those: `insertExplicitOwnership`,
    // `foldRetainRelease` and `expandAggregateOps` do neither, so a target runs them with one
    // context.
    //
    // Each dictionary maps a type to the answer of the function it is named after. A function
    // records only the answer for the type it was asked about, not the answers for the types it
    // visits on the way: the walk of `canReleaseRunUserCode` answers "no" for a class that it
    // is already examining, which is not the answer for that class on its own.
    Dictionary<IRType*, bool> holdsCountedReferencesCache;
    Dictionary<IRType*, bool> holdsComReferencesCache;
    Dictionary<IRType*, bool> canReleaseRunUserCodeCache;
};

/// Add explicit `retain` and `release` instructions for every counted reference in `module`.
void insertExplicitOwnership(IRModule* module, ExplicitOwnershipContext& context);

/// Remove every `keepAliveUntilHere` marker and every temp scope from `module`. A target that
/// cannot represent class instances has no reference whose release they could delay, so it
/// removes them right after linking instead of running `insertExplicitOwnership`.
void removeLifetimeMarkers(IRModule* module);

/// Replace the temp scopes of `module` with local variables that hold the references whose
/// release the program can observe, and that are marked with `keepAliveUntilHere` where their
/// scope ends. A target runs this as soon as `Optional`, interface and tuple values are
/// lowered to structs, which is when it can tell the references that a held value contains.
void materializeTempScopes(IRModule* module);

/// Remove the `keepAliveUntilHere` markers of `module` that `insertExplicitOwnership` ignores:
/// the ones whose value has a type for which `canReleaseRunUserCode` is false. A target runs
/// this as soon as `Optional`, interface and tuple values are lowered to structs, so that the
/// type legalization passes see no marker on a value they take apart.
void removeUnobservableKeepAliveMarkers(IRModule* module);

/// Return whether a value of `type` holds at least one counted reference, either because it is
/// a reference to a class instance or because it is an aggregate with a reference-holding
/// element. For example, `struct Holder { Node node; int count; }` holds one reference, and
/// `Node[4]` holds four.
bool holdsCountedReferences(ExplicitOwnershipContext& context, IRType* type);

/// Describes `retain` and `release` to `expandAggregateOps`: both apply to every counted
/// reference that their operand holds, so each affects exactly the types for which
/// `holdsCountedReferences` is true.
struct CountedReferenceOpPolicy : ElementwiseOpPolicy
{
    explicit CountedReferenceOpPolicy(ExplicitOwnershipContext& context)
        : m_context(context)
    {
    }

    bool isElementwiseOp(IROp op) const override;
    bool doesOpAffectType(IROp op, IRType* type) const override;

private:
    ExplicitOwnershipContext& m_context;
};

/// Return whether a value of `type` holds at least one reference to a COM interface, either
/// because it is such a reference or because it is an aggregate with an element that holds one.
///
/// `insertExplicitOwnership` does not count COM references. The C++ back end holds each of them
/// in a `ComPtr`, which releases its reference when it is assigned another one, so overwriting a
/// value of such a type can lower the count of an object without a `release` in the IR.
bool holdsComReferences(ExplicitOwnershipContext& context, IRType* type);

/// Return whether releasing a value of `type` can run code of the program, which makes the
/// point of the release observable.
///
/// A release runs such code when it destroys an object of a class that declares `__deinit`, or
/// an object that holds, directly or through other objects, a reference to an object of such a
/// class or a COM reference.
bool canReleaseRunUserCode(ExplicitOwnershipContext& context, IRType* type);

} // namespace Slang
