//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_WGSL, exit-code=2): -target wgsl -entry fwdEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_CPU, exit-code=2): -target cpp -entry fwdEntry -stage compute

// A recursive `Optional<T>` getter is auto force-inlined, and the autodiff pre-inline
// pass honors the decoration before the recursion check runs. The inline fixpoint's
// expansion-ancestry guard must bound that path — a recursive callee is never expanded
// into an expansion it already belongs to — so the compile terminates and the ordinary
// recursion diagnostics fire (E55201 on WGSL, E55219 on CPU) instead of hanging.

groupshared float g_sink;

struct AutoDecorated
{
    property Optional<float2> uv
    {
        get { return uv; }
//CHECK_WGSL:        ^^ recursion not allowed
//CHECK_WGSL:        ^^ recursion detected in call to 'AutoDecorated.uv.get', but the current code generation target does not allow recursion.
//CHECK_CPU:         ^^ force-inlined function cannot be recursive
//CHECK_CPU:         ^^ recursion detected in call to 'AutoDecorated.uv.get', but the callee is force-inlined: its body is expanded at each call site, so a force-inlined function cannot take part in a recursion cycle.
    }
};

[Differentiable]
float diffTarget(float x)
{
    AutoDecorated d;
    if (let u = d.uv)
    {
        g_sink += u.x;
    }
    return x;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void fwdEntry(uint3 tid : SV_DispatchThreadID)
{
    var p = diffPair(2.0f, 1.0f);
    g_sink += fwd_diff(diffTarget)(p).d;
}
