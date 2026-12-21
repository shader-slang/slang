// entry-point-not-found.slang

// An unknown `-entry` name is reported once, as E38000 with the name and a
// location, not also as an empty "undefined identifier" from the lookup.

//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-target spirv -entry mian
//TEST:SIMPLE(filecheck=CHECK,exit-code=2):-target cuda -entry mian

// CHECK-NOT: E30015
// CHECK-NOT: undefined identifier
// CHECK: error[E38000]: no function found matching entry point name 'mian'
// CHECK-NOT: E38000
// CHECK-NOT: E30015
// CHECK-NOT: undefined identifier

// A name with non-ASCII letters is still an identifier, so it is reported once too.

//TEST:SIMPLE(filecheck=NONASCII,exit-code=2):-target spirv -entry mäin

// NONASCII-NOT: undefined identifier
// NONASCII: error[E38000]: no function found matching entry point name 'mäin'
// NONASCII-NOT: undefined identifier

// When the name is more than an identifier, the lookup can fail in a part that
// E38000 does not mention (here the generic argument), so its errors are kept.

//TEST:SIMPLE(filecheck=GENERIC,exit-code=2):-target spirv -entry genericMain<MissingType>

// GENERIC-NOT: E38000
// GENERIC: error[E30015]: undefined identifier
// GENERIC-NOT: E30015
// GENERIC: error[E38000]: no function found matching entry point name 'genericMain<MissingType>'
// GENERIC-NOT: E30015
// GENERIC-NOT: E38000

// `$` is not an identifier character, so the lookup's error is kept for a name with one.

//TEST:SIMPLE(filecheck=DOLLAR,exit-code=2):-target spirv -entry ma$in

// DOLLAR: error[E30015]: undefined identifier
// DOLLAR: error[E38000]: no function found matching entry point name 'ma$in'

// A plain identifier that resolves keeps the lookup's diagnostics: a deprecated
// entry point is a warning, and a removed one is an error.

//TEST:SIMPLE(filecheck=DEPRECATED):-target spirv -entry deprecatedMain

// DEPRECATED: warning[E31200]: use of deprecated declaration
// DEPRECATED-NOT: E38000

//TEST:SIMPLE(filecheck=REMOVED,exit-code=2):-target spirv -entry removedMain

// REMOVED: error[E31207]: use of removed declaration
// REMOVED-NOT: E38000

[numthreads(64, 1, 1)]
[shader("compute")]
void main(uint3 tid: SV_DispatchThreadID, uniform uint* o)
{
    o[tid.x] = tid.x;
}

[numthreads(64, 1, 1)]
[shader("compute")]
void genericMain<T : __BuiltinFloatingPointType>(uint3 tid: SV_DispatchThreadID, uniform T* o)
{
    o[tid.x] = T(tid.x);
}

[deprecated("use main")]
[numthreads(64, 1, 1)]
[shader("compute")]
void deprecatedMain(uint3 tid: SV_DispatchThreadID, uniform uint* o)
{
    o[tid.x] = tid.x;
}

[RemovedSince(-1, "use main")]
[numthreads(64, 1, 1)]
[shader("compute")]
void removedMain(uint3 tid: SV_DispatchThreadID, uniform uint* o)
{
    o[tid.x] = tid.x;
}
