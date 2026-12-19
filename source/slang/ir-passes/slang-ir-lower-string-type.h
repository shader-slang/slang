// slang-ir-lower-string-type.h
#pragma once

namespace Slang
{
class DiagnosticSink;
struct IRModule;

/// Report each `static const` variable of `module` whose type holds a `String` to `sink`
/// (E41052).
///
/// A target that supports array objects runs this check before `replaceGlobalConstants`,
/// because a `String` is an object on such a target and a constant is not storage.
void checkStringConstants(IRModule* module, DiagnosticSink* sink);

/// Lower every `String` value of `module` to a reference to an array object of bytes.
///
/// A target that supports array objects (`doesTargetSupportArrayObjects`) runs this pass, so
/// that a `String` is a counted reference like any other and the back end needs no string type
/// of its own. The value is a nullable `RuntimeArrayObject<UInt8>`: null is the empty string,
/// and any other string is an array with the bytes of the string and a zero byte behind them,
/// so its length is the element count minus one and its bytes are a C string as they are.
///
/// The pass runs after the passes that give native calls their final signatures, which still
/// work with `String`, and before `materializeTempScopes`, which needs to see the reference that
/// a `pinInTempScope` keeps alive.
///
/// A string is an object that code creates and releases, so the pass copies a value at module
/// scope that holds one into the code that uses it. A call or a read of a variable at module
/// scope that takes or gives a string is the value of a constant. It runs once and cannot be
/// copied, so the pass reports each such value to `sink` (E41052), and lowers no `String` if
/// it reports any.
void lowerStringType(IRModule* module, DiagnosticSink* sink);

} // namespace Slang
