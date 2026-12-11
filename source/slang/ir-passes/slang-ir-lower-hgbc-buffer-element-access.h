#pragma once

namespace Slang
{
struct IRModule;

/// Rewrites each access through an `RWStructuredBuffer` element address in host code into an HGBC
/// readback or upload of that one element, because a device buffer has no host address.
void lowerHGBCBufferElementAccess(IRModule* module);
} // namespace Slang
