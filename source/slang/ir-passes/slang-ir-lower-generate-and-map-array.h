#pragma once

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
