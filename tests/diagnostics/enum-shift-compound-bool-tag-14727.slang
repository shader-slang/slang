//TEST:SIMPLE(diag=CHECK,exit-code=2,non-exhaustive):-target spirv

// Pin that the compound shift overloads reject a `bool`-tagged enum
// (shader-slang/slang#14727). A `bool` tag is a permitted enum
// representation, but no GPU target can emit a shift with a `bool` base, and
// before this gate the overloads accepted it: the synthesized `__EnumType`
// conformance satisfies the tag's builtin-integer bound with a placeholder
// witness, so with a runtime count the front end compiled the call and the
// back end produced SPIR-V that failed validation. The `where E.__Tag :
// IArithmetic` clause on both operators forces a real conformance lookup —
// every true integer tag conforms to `IArithmetic`, `bool` does not — so
// the call is rejected at the front end again, with the nonconformance
// named. The runtime count is the discriminating shape: a const count
// const-folded and hid the invalid shift. This test is non-exhaustive
// because the failing candidate list also prints every builtin
// `operator<<=`/`operator>>=` overload from the core module as a note.

enum Flag : bool { Off = false, On = true }

RWStructuredBuffer<uint> count;

int shiftLeftBoolTag()
{
    Flag f = Flag.On;
    f <<= count[0];
/*CHECK:
      ^^^ no overload for '<<=' applicable to arguments of type (Flag, uint)
      ^^^ type argument 'bool' does not conform to the required interface 'IArithmetic'
*/
    return int(f);
}

int shiftRightBoolTag()
{
    Flag f = Flag.On;
    f >>= count[0];
/*CHECK:
      ^^^ no overload for '>>=' applicable to arguments of type (Flag, uint)
      ^^^ type argument 'bool' does not conform to the required interface 'IArithmetic'
*/
    return int(f);
}
