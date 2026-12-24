// slang-ir-translate-global-varying-var.h
#pragma once

#include "slang/slang-target.h"

namespace Slang
{

struct IRModule;
struct CodeGenContext;

/// Translate GLSL-flavored global in/out variables into
/// entry point parameters with system value semantics.
void translateGlobalVaryingVar(IRModule* module, CodeGenContext* context);

/// Replace each `WorkgroupSize()` with the workgroup size of the entry point that reaches it.
/// Runs once entry-point clones and moved global initializers have settled which one that is.
void materializeWorkGroupSize(IRModule* module, CodeGenTarget target);

} // namespace Slang
