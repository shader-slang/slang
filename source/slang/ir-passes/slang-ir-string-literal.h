// slang-ir-string-literal.h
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

/// Give every value of the type `String` in `module` the type `StringLiteral`, for a target
/// that has no strings when the program runs.
void replaceStringTypeWithStringLiteralType(IRModule* module);

/// Replace every `getNativeStr` in `module` by a `castStringLiteral` of the same operand, for a
/// target on which a `String` is a `StringLiteral`.
void replaceGetNativeStrWithCastStringLiteral(IRModule* module);

/// Replace every `castStringLiteral` of `module` whose operand is a string literal by a literal
/// of the type of the cast, and every cast to the type of its operand by the operand.
void foldStringLiteralCasts(IRModule* module);

/// Replace the type `StringLiteral` in `module` by `NativeString`, and each conversion of a
/// `StringLiteral` by the operation on that pointer, for a target that has pointers.
void lowerStringLiteralType(IRModule* module);

/// Report every `castStringLiteral` that is left in `module`, and return `SLANG_FAIL` if there
/// is one.
Result checkStringLiteralCasts(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
