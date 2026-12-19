#include "slang/ir/slang-ir.h"

namespace Slang
{
// Set the format of each global texture to its `[format]`. A texture with no `[format]` and an
// unknown format gets one inferred from its element type, unless `inferFormat` is false.
void resolveTextureFormat(IRModule* module, bool inferFormat);
}
