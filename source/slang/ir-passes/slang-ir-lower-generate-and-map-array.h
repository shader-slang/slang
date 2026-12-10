#pragma once

// This file declares the IR pass that turns `generateArray` and `mapArray` instructions into
// loops. The array operations of the `slang.functional` module produce their result with one
// of these instructions, which calls a function once per element; no target has such an
// operation. An instruction whose result is not a fixed-size array is left unchanged, because
// it has no element count to loop over.
//
// The pass has two entry points because it runs at two stages: on each function that the
// dynamic-dispatch specialization analyzes, and on the whole module after specialization.

namespace Slang
{

struct IRFunc;
struct IRModule;

/// Replace each `generateArray` and `mapArray` instruction in `module` with a loop that calls
/// the element function once per element and stores each result into the array.
void lowerGenerateAndMapArray(IRModule* module);

/// Replace the `generateArray` and `mapArray` instructions in `func` the same way, and return
/// whether `func` had one to replace.
bool lowerGenerateAndMapArray(IRFunc* func);

} // namespace Slang
