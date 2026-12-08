// Test that a conformance to an interface marked [__RequiresExplicitConformanceIDs]
// is rejected when it does not attach an explicit [__ConformanceID(...)].

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):

[__RequiresExplicitConformanceIDs]
interface ILight
{
    float intensity();
}

struct PointLight : ILight
//CHECK:            ^^^^^^ conformance to an interface requiring explicit IDs has no ID
//CHECK:            ^^^^^^ Interface 'ILight' is marked [__RequiresExplicitConformanceIDs], so this conformance must attach an explicit ID with [__ConformanceID(...)].
{
    float intensity() { return 0.0; }
}

extension PointLight : ILight
//CHECK:               ^^^^^^ conformance to an interface requiring explicit IDs has no ID
//CHECK:               ^^^^^^ Interface 'ILight' is marked [__RequiresExplicitConformanceIDs], so this conformance must attach an explicit ID with [__ConformanceID(...)].
{
}
