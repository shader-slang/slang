// Test the best-effort check that rejects two conformances to one interface
// claiming the same explicit conformance ID.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

interface ILight
{
    float intensity();
}

struct A : [__ConformanceID(7)] ILight
{
    float intensity() { return 0.0; }
}

struct B : [__ConformanceID(7)] ILight
//CHECK:    ^^^^^^^^^^^^^^^ duplicate explicit conformance ID
//CHECK:    ^^^^^^^^^^^^^^^ Explicit conformance ID '7' is already used by another declared conformance to interface 'ILight'. Give each conformance a distinct ID.
//CHECK: the first conformance to use ID '7' on interface 'ILight' is here
{
    float intensity() { return 0.0; }
}

// Distinct IDs are fine.
struct C : [__ConformanceID(8)] ILight
{
    float intensity() { return 0.0; }
}
