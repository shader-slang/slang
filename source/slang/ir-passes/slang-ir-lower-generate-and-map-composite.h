#pragma once

// This file declares the IR pass that turns `generateComposite` and `mapComposite` instructions
// into loops. The array operations of the `slang.functional` module produce their result with
// one of these instructions, which calls a function once per element; no target has such an
// operation.

namespace Slang
{

struct IRModule;

/// Replace each `generateComposite` and `mapComposite` instruction in `module` with a loop that
/// calls the element function once per element and stores each result into the composite value.
void lowerGenerateAndMapComposite(IRModule* module);

} // namespace Slang
