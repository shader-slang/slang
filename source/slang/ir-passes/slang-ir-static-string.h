// slang-ir-static-string.h
#pragma once

#include "core/slang-basic.h"
#include "slang-com-helper.h"

namespace Slang
{

struct IRModule;
struct IRType;
class DiagnosticSink;

/// Replace every use of the string type `oldType` in `module` by `newType`, except as the type
/// of a string literal.
void replaceStringTypeOfValues(IRModule* module, IRType* oldType, IRType* newType);

/// Give every value of the type `String` in `module` the type `StaticString`, for a target
/// that has no strings when the program runs.
void replaceStringTypeWithStaticStringType(IRModule* module);

/// Replace every `getNativeStr` in `module` by a `castStaticString` of the same operand, for a
/// target on which a `String` is a `StaticString`.
void replaceGetNativeStrWithCastStaticString(IRModule* module);

/// Replace every `castStaticString` of `module` whose operand is a string literal by a literal
/// of the type of the cast, and every cast to the type of its operand by the operand.
void foldStaticStringCasts(IRModule* module);

/// Replace the type `StaticString` in `module` by `NativeString`, and each conversion of a
/// `StaticString` by the operation on that pointer, for a target that has pointers.
void lowerStaticStringType(IRModule* module);

/// Report every `castStaticString` that is left in `module`, and return `SLANG_FAIL` if there
/// is one.
Result checkStaticStringCasts(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
