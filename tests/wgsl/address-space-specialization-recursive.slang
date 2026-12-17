//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_WGSL, exit-code=2): -target wgsl -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_GLSL, exit-code=2): -target glsl -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_METAL, exit-code=2): -target metal -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_MUTUAL, exit-code=2): -target wgsl -disable-non-essential-validations -entry mutualEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_DEFAULT, exit-code=2): -target wgsl -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_SPIRV, exit-code=2): -target spirv -disable-non-essential-validations -entry selfEntry -stage compute
//TEST:SIMPLE: -target spirv -disable-non-essential-validations -entry ptrEntry -stage compute -o ptr-entry.spv

// With -disable-non-essential-validations the non-essential recursion validation is
// skipped, and a cyclic call graph used to loop the address-space specialization
// worklist forever on the WGSL/GLSL/Metal paths (the `workList.add(callee)` re-enqueue
// for calls without pointer arguments never drains while the loop bound is
// re-evaluated). The pass now bounds that re-enqueue and diagnoses the cycle itself, so
// the flagged compile terminates with the ordinary recursion diagnostic instead of
// hanging, on every target that uses the pass (the SPIR-V entry pins the shared entry
// through the SPIR-V legalizer's sink). The default-flags entry pins that default
// flags still produce the recursion error (at this call site the validation pass and
// the in-pass diagnosis are indistinguishable: same diagnostic, same location, same
// exit code). The pointer-arg entry pins the pass's scope boundary: a cycle whose
// recursive call passes a pointer argument converges through the specialization key
// cache instead of the bounded re-enqueue, so it is not diagnosed by this pass under
// the flag — whether it should be is a policy question (running the recursion
// validation unconditionally), left to maintainers. The shape is only reachable on
// SPIR-V; the WGSL/GLSL/Metal entry-availability check rejects it first.

groupshared float g_sink;

float helper(float x)
{
    if (x <= 0)
        return 0;
    return helper(x - 1) * 0.5;
//CHECK_WGSL:    ^ recursion not allowed
//CHECK_WGSL:    ^ recursion detected in call to 'helper', but the current code generation target does not allow recursion.
//CHECK_GLSL:    ^ recursion not allowed
//CHECK_GLSL:    ^ recursion detected in call to 'helper', but the current code generation target does not allow recursion.
//CHECK_METAL:   ^ recursion not allowed
//CHECK_METAL:   ^ recursion detected in call to 'helper', but the current code generation target does not allow recursion.
//CHECK_DEFAULT: ^ recursion not allowed
//CHECK_DEFAULT: ^ recursion detected in call to 'helper', but the current code generation target does not allow recursion.
//CHECK_SPIRV:   ^ recursion not allowed
//CHECK_SPIRV:   ^ recursion detected in call to 'helper', but the current code generation target does not allow recursion.
}

[shader("compute")]
[numthreads(1, 1, 1)]
void selfEntry(uint3 tid : SV_DispatchThreadID)
{
    g_sink += helper(3);
}

float ping(int n);
float pong(int n)
{
    if (n <= 0)
        return 0;
    return ping(n - 1) * 0.5;
//CHECK_MUTUAL:^ recursion not allowed
//CHECK_MUTUAL:^ recursion detected in call to 'ping', but the current code generation target does not allow recursion.
}
float ping(int n)
{
    if (n <= 0)
        return 0;
    return pong(n - 1) * 0.5;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void mutualEntry(uint3 tid : SV_DispatchThreadID)
{
    g_sink += ping(3);
}

RWStructuredBuffer<float> g_buf;

// The recursive call passes a pointer argument, so it takes the specialization key-cache
// path rather than the bounded re-enqueue and is not diagnosed by the pass (see above).
float ptrRec(float* p)
{
    return ptrRec(p) * 0.5;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void ptrEntry(uint3 tid : SV_DispatchThreadID)
{
    g_buf[0] += ptrRec(&g_buf[0]);
}
