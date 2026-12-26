// slang-ir-any-value-marshalling.h
#pragma once

#include "core/slang-common.h"

namespace Slang
{
struct IRType;
struct IRModule;
class TargetProgram;
class TargetRequest;

/// Generates functions that pack and unpack `AnyValue`s, and replaces
/// all `IRPackAnyValue` and `IRUnpackAnyValue` instructions with calls
/// to these packing/unpacking functions.
/// This is a sub-pass of lower-generics.
void generateAnyValueMarshallingFunctions(IRModule* module, TargetProgram* targetProgram);


/// Get the AnyValue size required to hold a value of `type`.
SlangInt getAnyValueSize(IRType* type, TargetRequest* targetReq);

/// Return whether a value of `type` can be packed into an `AnyValue` on the target. A pass
/// reports a type that cannot be packed before it creates a pack or an unpack of that type.
bool canTypeBePackedIntoAnyValue(IRType* type, TargetRequest* targetReq);
} // namespace Slang
