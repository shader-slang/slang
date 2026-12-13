// slang-ir-fold-retain-release.h
#pragma once

namespace Slang
{
struct ExplicitOwnershipContext;
struct IRModule;

/// Remove the `retain` and `release` instructions in `module` that are redundant, and return
/// whether anything changed.
///
/// The pass folds a `retain` against the `release` that cancels it, also across a call that
/// cannot drop the reference a local variable holds, and merges the releases of one value on
/// every path into a block into a single release in that block. The implementation file states
/// each rule with an example.
///
/// The pass runs after `insertExplicitOwnership`. It relies on the effects of `retain`, `release`
/// and `freeObject`, and on a memory location holding a reference of its own to every object it
/// refers to, which the implementation file documents. It does not rely on where the ownership
/// pass places those instructions. It shares `ownershipContext` with that pass, which has
/// already answered most of the questions about types that this pass asks.
bool foldRetainRelease(IRModule* module, ExplicitOwnershipContext& ownershipContext);

} // namespace Slang
