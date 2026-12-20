#include "slang/ir/slang-ir.h"

namespace Slang
{
// Rebuild the IR type of each global texture (or array of textures) with its storage format, and
// propagate the new type to the instructions derived from it. The format is the variable's
// `[format]` when it has one; otherwise an unknown format is inferred from the element type,
// unless `inferFormat` is false.
void resolveTextureFormat(IRModule* module, bool inferFormat);
}
