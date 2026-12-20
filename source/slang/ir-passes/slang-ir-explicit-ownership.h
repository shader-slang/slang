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
// reference-holding type: a class reference, a reference to a COM interface (`ComPtr`), or an
// aggregate (struct, array, tuple) with a reference-holding element.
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
// * An `out` parameter passes memory without a value in it: the callee never reads what the
//   caller left there, and stores its result without releasing anything. The caller owns the
//   references of that result, and gives up the references that the argument holds before the
//   call. The pass makes both sides explicit. In the caller, it stores a value whose
//   references are null into the argument right before the call, which releases the old
//   contents like any other store and leaves the argument defined if the callee returns
//   without writing it. In the callee, it treats the parameter like a variable that the
//   function does not release: the first store overwrites nothing, and a parameter that may be
//   accessed before that store gets null references at the start of the function. An `inout`
//   or `ref` parameter passes memory that holds a value, so a store to it in the callee
//   releases that value.
// * A memory location of a reference-holding type that has a value always holds owned
//   references or null. A store releases the value it overwrites, a variable releases its
//   contents when its address is no longer used, and the fields of an object are released when
//   the object is freed.
// * A variable starts out holding null references, which the pass makes explicit. It stores a
//   value in which every reference is null into a local variable that may be read before its
//   first store, and it makes such a value the initializer of a global variable that has none.
// * A reference to a COM interface follows the same rules, and they are the rules of COM: a
//   method borrows the references it is passed, returns a reference that its caller owns, and
//   writes an `out` parameter without releasing what the memory held. Native code and Slang
//   code therefore pass COM references to each other as they are (see
//   `NativeCallMarshallingContext::getNativeType`). `retain` and `release` of such a reference
//   call `addRef` and `release` on the object, whether a Slang class or native code implements
//   it. `makeExistential`, which makes a COM reference from a class reference, acquires its
//   operand like an aggregate constructor: the result refers to the same object and keeps the
//   reference that the operand held.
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
// A program can tell when a reference is released only if the release runs code of the
// program: the deinitializer of the object's class, the destruction of another object whose
// class has one, or the release of a COM reference, which can run whatever the code behind the
// interface does (see `canReleaseRunUserCode`). The pass ignores a marker whose operand has no
// such type, so a value of any other type is still released after its last use.
//
// ## Pinned references
//
// A raw pointer into the memory of an object is valid only while the object is alive, and the
// IR does not track where such a pointer goes. Two places create one from a reference that
// would otherwise be released after its last use, and both state how long the object has to
// stay alive. The conversion of a `String` to a `NativeString` gives a pointer into the string's
// array of bytes, which the language keeps valid until the full expression that contains the
// conversion has been evaluated: lowering pins the string in the temp scope of the expression
// with `pinInTempScope`, and `materializeTempScopes` gives the pinned reference a variable that
// is marked with `keepPinnedUntilHere` where the scope ends. The call of a native function
// passes a `String` argument as such a pointer, and the pass that makes the call marks the
// argument with `keepPinnedUntilHere` behind the call. The pass treats a `keepPinnedUntilHere`
// marker as a use of its operand whatever the type of the operand is, and removes the markers
// when it is done.
//
// ## Global variables of an image that is unloaded
//
// A global variable holds its references until it is assigned, and a program does not release
// them when it ends. A shared library, or the code that the JIT loaded, can be unloaded while
// its process keeps running, and the objects that its global variables refer to would then
// stay behind for the rest of the process, with deinitializers whose code is gone. For a target
// whose image is told when it is unloaded this way, the pass generates one function, marked
// with `GlobalVarReleaseFunctionDecoration`, that stores a value whose references are null
// into each global variable that holds references, in the reverse of the order of the
// variables in the module, which is the order in which the image initializes them. A store
// releases the value it overwrites, so each variable is null before the objects it referred to
// are destroyed: a deinitializer that runs then finds null in that variable and in the
// variables that follow it in the module. The back end makes the image call the function when
// it is unloaded, and never when the process ends.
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
struct IRFunc;
struct IRInst;
struct IRModule;
struct IRType;

/// Remembers the answers of `holdsCountedReferences` and `canReleaseRunUserCode`, which the
/// passes that work with counted references ask about the same types for every instruction.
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
    Dictionary<IRType*, bool> canReleaseRunUserCodeCache;
};

/// Says whether the image that a module is compiled into releases the references of its global
/// variables when it is unloaded while its process keeps running.
enum class GlobalVarRelease
{
    /// The image never releases them, as an executable, or it is not told when it is unloaded.
    Never,
    /// The image releases them when it is unloaded, so the module needs the function that does.
    WhenImageIsUnloaded,
};

/// Add explicit `retain` and `release` instructions for every counted reference in `module`.
/// With `GlobalVarRelease::WhenImageIsUnloaded`, the pass also adds the function that releases
/// the references of the global variables, if a global variable holds one.
void insertExplicitOwnership(
    IRModule* module,
    ExplicitOwnershipContext& context,
    GlobalVarRelease globalVarRelease);

/// Return the function of `module` that releases the references of its global variables, which
/// `insertExplicitOwnership` adds, or null if the module has none.
IRFunc* findGlobalVarReleaseFunc(IRModule* module);

/// Remove every `keepAliveUntilHere` and `keepPinnedUntilHere` marker and every temp scope from
/// `module`. A target that cannot represent class instances has no reference whose release they
/// could delay, so it removes them right after linking instead of running
/// `insertExplicitOwnership`.
void removeLifetimeMarkers(IRModule* module);

/// Replace the temp scopes of `module` with local variables that hold the references whose
/// release the program can observe and the references that the scopes pin, and that are marked
/// with `keepAliveUntilHere` or `keepPinnedUntilHere` where their scope ends. A target runs this
/// as soon as `Optional`, interface and tuple values are lowered to structs, which is when it
/// can tell the references that a held value contains.
void materializeTempScopes(IRModule* module);

/// Remove the `keepAliveUntilHere` markers of `module` that `insertExplicitOwnership` ignores:
/// the ones whose value has a type for which `canReleaseRunUserCode` is false. A target runs
/// this as soon as `Optional`, interface and tuple values are lowered to structs, so that the
/// type legalization passes see no marker on a value they take apart.
void removeUnobservableKeepAliveMarkers(IRModule* module);

/// Return whether a value of `type` holds at least one counted reference, either because it is
/// a reference to a class instance or to a COM interface, or because it is an aggregate with a
/// reference-holding element. For example, `struct Holder { Node node; int count; }` holds one
/// reference, and `Node[4]` holds four.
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

/// Return whether releasing a value of `type` can run code of the program, which makes the
/// point of the release observable.
///
/// A release runs such code when it releases a COM reference, because the code behind the
/// interface decides what the release does, or when it destroys an object of a class that
/// declares `__deinit`, or an object that holds such a reference directly or through other
/// objects.
bool canReleaseRunUserCode(ExplicitOwnershipContext& context, IRType* type);

} // namespace Slang
