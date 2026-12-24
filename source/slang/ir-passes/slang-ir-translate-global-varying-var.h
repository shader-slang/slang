// slang-ir-translate-global-varying-var.h
#pragma once

namespace Slang
{

struct IRModule;
struct CodeGenContext;

/// Translate GLSL-flavored global in/out variables into
/// entry point parameters with system value semantics.
void translateGlobalVaryingVar(IRModule* module, CodeGenContext* context);

/// how `materializeWorkGroupSize` treats a Metal entry point whose dispatch sets the size.
enum class MetalDispatchSize
{
    Ignore,
    Defer,
    Read,
};

/// replaces each `WorkgroupSize()` with the threadgroup size of the entry point that reaches it.
/// `Defer` leaves the uses of a dispatch-sized entry point, and `Read` reads them at run time.
void materializeWorkGroupSize(IRModule* module, MetalDispatchSize dispatchSize);

} // namespace Slang
