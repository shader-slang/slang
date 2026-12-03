// slang-ir-fold-retain-release.h
#pragma once

namespace Slang
{
struct IRModule;

/// Remove the `retain` and `release` instructions in `module` that cancel each other, and return
/// whether anything was removed.
///
/// The pass runs after `insertExplicitOwnership`. It relies only on the effects of `retain`,
/// `release` and `freeObject`, which the implementation file documents, and not on the
/// conventions by which those instructions were inserted.
bool foldRetainRelease(IRModule* module);

} // namespace Slang
