// Test argument checking for [__ConformanceID(...)].

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK, non-exhaustive):

interface ILight
{
    float intensity();
}

int runtimeValue() { return 3; }

// The argument must be a compile-time constant.
struct A : [__ConformanceID(runtimeValue())] ILight
//CHECK:                                ^ expression does not evaluate to a compile-time constant
{
    float intensity() { return 0.0; }
}

// The attribute takes exactly one argument.
struct B : [__ConformanceID(1, 2)] ILight
//CHECK:    ^^^^^^^^^^^^^^^ wrong number of attribute arguments
//CHECK:    ^^^^^^^^^^^^^^^ attribute '__ConformanceID' expects 1 arguments (2 provided)
{
    float intensity() { return 0.0; }
}

// Negative values are reserved (e.g. -1 means "no explicit ID" on the API paths).
struct C : [__ConformanceID(-3)] ILight
//CHECK:    ^^^^^^^^^^^^^^^ invalid conformance ID value
//CHECK:    ^^^^^^^^^^^^^^^ The conformance ID given to [__ConformanceID(...)] must be a compile-time constant expression of integer or enum type, in the non-negative 32-bit range.
{
    float intensity() { return 0.0; }
}

// Values above the 32-bit range are rejected rather than truncated at lowering.
struct E : [__ConformanceID(0x100000000)] ILight
//CHECK:    ^^^^^^^^^^^^^^^ invalid conformance ID value
{
    float intensity() { return 0.0; }
}

// A conformance ID is only meaningful on a conformance to an interface.
struct Concrete { int x; }
struct D : [__ConformanceID(3)] Concrete
//CHECK:    ^^^^^^^^^^^^^^^ conformance ID attribute on a non-interface base
//CHECK:    ^^^^^^^^^^^^^^^ [__ConformanceID(...)] can only be attached to a conformance to an interface, and 'Concrete' is not an interface.
{
    int y;
}
