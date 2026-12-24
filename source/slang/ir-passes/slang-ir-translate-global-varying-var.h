// slang-ir-translate-global-varying-var.h
#pragma once

namespace Slang
{

struct IRModule;
struct CodeGenContext;

/// Translate GLSL-flavored global in/out variables into
/// entry point parameters with system value semantics.
void translateGlobalVaryingVar(IRModule* module, CodeGenContext* context);

/// replaces each `WorkgroupSize()` with the threadgroup size of the entry point that reaches it.
/// with `useMetalDispatchSize`, a Metal entry point sized by its dispatch reads it at run time.
void materializeWorkGroupSize(IRModule* module, bool useMetalDispatchSize);

} // namespace Slang
