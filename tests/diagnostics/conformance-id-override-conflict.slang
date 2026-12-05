// An explicit ID given through the `-conformance` option must agree with the
// conformance's source-declared [__ConformanceID(...)] ID: a conflict is
// diagnosed instead of silently preferring either source at link time.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-conformance PointLight:ILight=7

interface ILight
{
    float intensity();
}

struct PointLight : [__ConformanceID(5)] ILight
{
    float intensity() { return 0.0; }
}

//CHECK: conflicting explicit conformance IDs
//CHECK: Conformance of 'PointLight' to interface 'ILight' is given explicit ID '5' with [__ConformanceID(...)] and ID '7' by the API or `-conformance` option.
