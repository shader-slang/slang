#include "slang/ir/slang-ir.h"

namespace Slang
{
// Rebuild the IR type of each global texture (or array of textures) with its storage format, and
// propagate the new type to the instructions derived from it. The format is the variable's
// `[format]` when it has one. Otherwise, when `inferFormat` is true and the type's format is still
// unknown, a format is inferred from the element type. When neither gives a format, the texture is
// left unchanged.
void resolveTextureFormat(IRModule* module, bool inferFormat);
}
