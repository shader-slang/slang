#pragma once

namespace Slang
{
struct IRModule;

/// Turn each run of stores that assigns every field of a struct variable holding a counted
/// reference into one store of a `makeStruct`. `module` must be specialized, with its `Optional`
/// types lowered, so that every such struct type lists its fields.
void foldFieldwiseInitialization(IRModule* module);

} // namespace Slang
