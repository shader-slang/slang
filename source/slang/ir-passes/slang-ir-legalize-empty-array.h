#pragma once

namespace Slang
{
struct IRModule;
class DiagnosticSink;

/// Replace zero-sized arrays with `void`. Accessing an element or taking its
/// address produces poison, which can expose reads and writes through undefined
/// pointers, buffers or images. Fold recognized reads to poison and drop writes.
/// Running this again after resource splitting handles newly exposed accesses.
void legalizeEmptyArray(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
