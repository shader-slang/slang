// slang-ir-lower-com-methods.h
#pragma once

#include "compiler-core/slang-artifact.h"

namespace Slang
{

struct IRModule;
class DiagnosticSink;

/// Lower the signature of COM interface methods out of types that
/// cannot appear in a COM interface. For example, String, List and Result all need to be
/// translated. `artifactStyle` tells whether the target counts references, as a host target does.
void lowerComMethods(IRModule* module, ArtifactStyle artifactStyle, DiagnosticSink* sink);

} // namespace Slang
