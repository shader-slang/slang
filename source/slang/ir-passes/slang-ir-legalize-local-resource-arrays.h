// slang-ir-legalize-local-resource-arrays.h
#pragma once

namespace Slang
{
struct IRModule;
class TargetRequest;

/// Splits function-local resource arrays on targets that restrict their storage. Every use must
/// load or store through a constant in-range index, and each read must follow a write to that
/// element on every reaching path. Returns true if any array was split.
bool legalizeLocalResourceArrays(IRModule* module, TargetRequest* target);

} // namespace Slang
