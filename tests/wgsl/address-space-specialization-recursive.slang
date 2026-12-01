//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_WGSL, exit-code=2): -target wgsl -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_GLSL, exit-code=2): -target glsl -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_METAL, exit-code=2): -target metal -disable-non-essential-validations -entry selfEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_MUTUAL, exit-code=2): -target wgsl -disable-non-essential-validations -entry mutualEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_DEFAULT, exit-code=2): -target wgsl -entry selfEntry -stage compute

// With -disable-non-essential-validations the front-end recursion check is skipped,
// and a cyclic call graph used to loop the address-space specialization worklist
// forever on the WGSL/GLSL/Metal paths (the `workList.add(callee)` re-enqueue for
// calls without pointer arguments never drains while the loop bound is re-evaluated).
// The pass now bounds that re-enqueue and diagnoses the cycle itself, so the flagged
// compile terminates with the ordinary recursion diagnostic instead of hanging. The
// default-flags entry pins that the front-end check still fires first.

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
