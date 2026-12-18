// slang-ir-string-literal.h
#pragma once

#include "core/slang-basic.h"
#include "slang-com-helper.h"

namespace Slang
{

struct IRModule;
struct IRType;
class DiagnosticSink;

/// Replace every use of the type `String` in `module` by `newType`, except as the type of a
/// string literal, which stays the constant that decorations and later passes refer to.
void replaceStringTypeOfValues(IRModule* module, IRType* newType);

/// Give every value of the type `String` in `module` the type `StringLiteral`.
///
/// A target that has no strings when the program runs uses the pass, because a `String` in code
/// for such a target is a text that is known when the program is compiled, which is what a
/// `StringLiteral` is.
void replaceStringTypeWithStringLiteralType(IRModule* module);

/// Replace every `getNativeStr` in `module` by a `castStringLiteral` of the same operand.
///
/// A target on which a `String` is a `StringLiteral` and has no form in the program that runs
/// uses the pass, because the conversion to `NativeString` then reads the text of its operand.
void replaceGetNativeStrWithCastStringLiteral(IRModule* module);

/// Replace every `castStringLiteral` of `module` whose result is known: a cast of a string
/// literal becomes a literal of the type of the cast, and a cast to the type that its operand
/// already has becomes the operand.
///
/// A block parameter of the type `StringLiteral` that every branch to its block gives one
/// value is replaced by that value as well, which is the form that the result of an inlined
/// call has when the callee has one `return` behind a loop or a branch.
void foldStringLiteralCasts(IRModule* module);

/// Report every `castStringLiteral` that `foldStringLiteralCasts` left in `module`, which reads
/// the text of a value that is not a string literal. Returns `SLANG_FAIL` if there is one.
Result checkStringLiteralCasts(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
