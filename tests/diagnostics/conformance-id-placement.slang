// Test that [__ConformanceID(...)] is diagnosed on positions where the ID can never
// identify a single runtime conformance: an interface refinement, a generic
// conformance, and a generic extension — and that a requires-explicit interface as a
// later `&` conjunction element gets a message naming the workaround instead of the
// generic missing-ID error.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

interface IBase
{
    float f();
}

// A refinement does not produce a witness table of its own, so the ID would have no
// effect on runtime dispatch.
interface IRefined : [__ConformanceID(3)] IBase
//CHECK:              ^^^^^^^^^^^^^^^ conformance ID attribute on an interface refinement
//CHECK:              ^^^^^^^^^^^^^^^ [__ConformanceID(...)] can only be attached to a conformance that produces its own witness table, but 'IBase' is being refined here, so the ID would have no effect. Attach the ID to the types that conform to 'IBase' instead.
{
}

// An explicit ID on a generic conformance would be shared by every instantiation, so
// it cannot identify a single one.
struct GenImpl<T> : [__ConformanceID(1)] IBase
//CHECK:             ^^^^^^^^^^^^^^^ conformance ID attribute on a generic conformance
//CHECK:             ^^^^^^^^^^^^^^^ [__ConformanceID(...)] is not supported on a generic conformance yet: every instantiation would share ID '1', which cannot identify one of them. Use a non-generic conformance, or let this one receive an automatically assigned ID.
{
    float f() { return 0.0; }
}

// A generic extension of an interface is a refinement too: it makes every conforming
// type satisfy the refined interface at once, with no single witness table of its
// own, so the ID has no effect.
extension<T : IRefined> T : [__ConformanceID(4)] IBase
//CHECK:                     ^^^^^^^^^^^^^^^ conformance ID attribute on an interface refinement
//CHECK:                     ^^^^^^^^^^^^^^^ [__ConformanceID(...)] can only be attached to a conformance that produces its own witness table, but 'IBase' is being refined here, so the ID would have no effect. Attach the ID to the types that conform to 'IBase' instead.
{
    float f() { return 0.0; }
}

// A requires-explicit interface cannot be a later `&` element: no attribute position
// exists for it, so the diagnostic says where to spell the ID instead.
[__RequiresExplicitConformanceIDs]
interface IStrict
{
    float g();
}

interface IOther { }

struct WithConjunction : IOther & IStrict
//CHECK:                        ^ explicit conformance ID unavailable on a conjunction element
//CHECK:                        ^ Interface 'IStrict' requires an explicit conformance ID, but this base is a later element of an `&` conjunction, which cannot carry [__ConformanceID(...)]. Name the interface as the first element of the conjunction, or in its own inheritance clause.
{
    float g() { return 0.0; }
}

// The FIRST element of the conjunction is the original clause, where an attribute
// can be spelled, so it gets the ordinary missing-ID error — not the
// conjunction-element message.
struct FirstConj : IStrict & IOther
//CHECK:                   ^ conformance to an interface requiring explicit IDs has no ID
//CHECK:                   ^ Interface 'IStrict' is marked [__RequiresExplicitConformanceIDs], so this conformance must attach an explicit ID with [__ConformanceID(...)].
{
    float g() { return 0.0; }
}

// An attribute on the FIRST element of a conjunction is legal and satisfies the
// requirement: this struct must compile with no diagnostic.
struct PosConj : [__ConformanceID(1)] IStrict & IOther
{
    float g() { return 0.0; }
}

// A link-time alias delegates its conformance to the aliased implementation's witness
// table, which carries that implementation's own ID, so an attribute here would never
// materialize.
struct Impl : IBase
{
    float f() { return 0.0; }
}

struct Alias : [__ConformanceID(9)] IBase = Impl;
//CHECK:        ^^^^^^^^^^^^^^^ conformance ID attribute on a link-time type alias
//CHECK:        ^^^^^^^^^^^^^^^ [__ConformanceID(...)] cannot be attached to the conformance of a link-time type alias: 'Alias' delegates its conformance to the aliased implementation, whose witness table carries that implementation's own ID. Attach the attribute to the implementation's conformance instead.

// The diagnosed IDs above are not recorded in the duplicate-ID map, so the first real
// conformance may use the value the refinement tried to claim.
struct RealImpl : [__ConformanceID(3)] IBase
{
    float f() { return 0.0; }
}

// A refinement base that carries an attribute gets the ID-on-refinement error and not
// the requires-explicit refinement ban — most specific error first.
interface IRefinedStrict : [__ConformanceID(4)] IStrict
//CHECK:                    ^^^^^^^^^^^^^^^ conformance ID attribute on an interface refinement
//CHECK:                    ^^^^^^^^^^^^^^^ [__ConformanceID(...)] can only be attached to a conformance that produces its own witness table, but 'IStrict' is being refined here, so the ID would have no effect. Attach the ID to the types that conform to 'IStrict' instead.
{
}

// A generic conformance to a requires-explicit interface has no in-fix spelling —
// attaching an attribute triggers the generic ban, leaving it off triggers the
// missing-ID rule — so it gets the dedicated combination message.
struct GenStrict<T> : IStrict
//CHECK:              ^^^^^^^ generic conformance to an interface requiring explicit IDs
//CHECK:              ^^^^^^^ Interface 'IStrict' requires an explicit conformance ID, but this conformance is generic: each instantiation would need its own distinct ID, which a generic conformance cannot spell. Conform with a non-generic type instead.
{
    float g() { return 0.0; }
}

// A conformance nested inside a generic container, at any depth, shares the same
// hazard: one declaration, many instantiations.
struct Outer<T>
{
    struct Plain : [__ConformanceID(1)] IBase
    //CHECK:        ^^^^^^^^^^^^^^^ conformance ID attribute on a generic conformance
    //CHECK:        ^^^^^^^^^^^^^^^ [__ConformanceID(...)] is not supported on a generic conformance yet: every instantiation would share ID '1', which cannot identify one of them. Use a non-generic conformance, or let this one receive an automatically assigned ID.
    {
        float f() { return 0.0; }
    }
}
