// slang-ir-com-interface.cpp
#pragma once

#include "compiler-core/slang-artifact.h"

namespace Slang
{

struct IRModule;
class DiagnosticSink;

/// Lower com interface types.
/// A use of `IRInterfaceType` with `IRComInterfaceDecoration`, or of the `IRThisType` of such an
/// interface, is translated into `IRComPtrType`, a counted reference, on a host target, and into
/// `IRNativePtrType`, a pointer that is not counted, on a kernel target.
void lowerComInterfaces(IRModule* module, ArtifactStyle artifactStyle, DiagnosticSink* sink);

} // namespace Slang
