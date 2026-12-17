//TEST:SIMPLE(diag=CHECK,exit-code=2):-target spirv

// Pin that an enum whose own generic base asks for its conformance produces
// the cyclic-reference diagnostic rather than a crash (shader-slang/slang#14722):
// checking `ERec : IRec<ERec>` solves `ERec`'s `T : __BuiltinIntegerType` witness
// constraint while the enum is still mid-check, before its tag type is assigned,
// so the enum-to-tag nomination in generic argument inference must simply find
// nothing to nominate and leave the cyclic-reference diagnosis in charge. A
// fatal diagnostic aborts compilation, so this case lives in its own file.

interface IRec<T : __BuiltinIntegerType> {}

enum ERec : IRec<ERec> { A }
//CHECK:    ^^^^ cyclic reference '$inheritance'
