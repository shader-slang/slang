// Test that an interface may not refine an interface marked
// [__RequiresExplicitConformanceIDs] (first-pass restriction).

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

[__RequiresExplicitConformanceIDs]
interface IBase
{
}

interface IRefined : IBase
//CHECK:             ^^^^^ interface refines an interface that requires explicit conformance IDs
//CHECK:             ^^^^^ Interface 'IRefined' refines interface 'IBase', which is marked [__RequiresExplicitConformanceIDs]. Refining such an interface is not currently supported.
{
}

// Marking the refining interface with [__RequiresExplicitConformanceIDs]
// does not lift the ban.
[__RequiresExplicitConformanceIDs]
interface IRefined2 : IBase
//CHECK:              ^^^^^ interface refines an interface that requires explicit conformance IDs
//CHECK:              ^^^^^ Interface 'IRefined2' refines interface 'IBase', which is marked [__RequiresExplicitConformanceIDs]. Refining such an interface is not currently supported.
{
}

// A generic extension that adds a conformance to an interface is a refinement too: it
// makes every conforming type satisfy the requires-explicit interface with no position
// to spell a per-type ID in, so the same ban applies.
interface IPlain
{
}

extension<T : IPlain> T : IBase
//CHECK:                  ^^^^^ interface refines an interface that requires explicit conformance IDs
//CHECK:                  ^^^^^ Interface 'T' refines interface 'IBase', which is marked [__RequiresExplicitConformanceIDs]. Refining such an interface is not currently supported.
{
}
