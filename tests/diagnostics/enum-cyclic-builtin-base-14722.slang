//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin that an enum whose own generic base asks for its conformance produces
// the cyclic-reference diagnostic rather than a crash (shader-slang/slang#14722):
// checking `ERec : IRec<ERec>` solves `ERec`'s `T : __BuiltinIntegerType` witness
// constraint while the enum is still mid-check. The enum-to-tag nomination in
// generic argument inference does not apply here because `ERec` is an explicitly
// written generic argument (`CallerProvidedOrdinaryArg`), so the nomination's
// argument-provenance gate declines before anything else. The null-tag guard in
// the same helper is a second, defense-in-depth safety: mid-check the enum's
// tag type is not yet assigned, and if some other path ever reached the
// nomination with a mid-check enum, it would still find nothing to nominate
// rather than crash. Either way the cyclic-reference diagnosis stays in charge.
// This is a no-crash pin that passes identically without the change — the
// cyclic diagnostic pre-exists it — so it is not a behavioral regression test
// of the nomination itself.

interface IRec<T : __BuiltinIntegerType> {}

enum ERec : IRec<ERec> { A }
//CHECK:    ^^^^ cyclic reference '$inheritance'
