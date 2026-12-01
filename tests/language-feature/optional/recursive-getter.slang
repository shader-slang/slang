//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_AUTO, exit-code=2): -target cpp -entry autoEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_EXPLICIT, exit-code=2): -target cpp -entry explicitEntry -stage compute

// A force-inlined function's body is expanded at each call site, so a recursion cycle it
// takes part in never terminates the inline fixpoint. CPU codegen otherwise allows
// recursion, so this is diagnosed specifically for force-inlined functions: the
// auto-decorated `Optional<T>` getter in the first case, an explicit `[ForceInline]` in
// the second (which hung the compiler on CPU targets before the diagnosis existed).

groupshared float g_sink;

struct AutoDecorated
{
    property Optional<float2> uv
    {
        get { return uv; }
//CHECK_AUTO:        ^^ force-inlined function cannot be recursive
//CHECK_AUTO:        ^^ recursion detected in call to 'AutoDecorated.uv.get', but the callee is force-inlined: its body is expanded at each call site, so a force-inlined function cannot take part in a recursion cycle.
    }
};

[shader("compute")]
[numthreads(1, 1, 1)]
void autoEntry(uint3 tid : SV_DispatchThreadID)
{
    AutoDecorated d;
    if (let x = d.uv)
    {
        g_sink += x.x;
    }
}

struct ExplicitDecorated
{
    property float2 uv
    {
        [ForceInline]
        get { return uv; }
//CHECK_EXPLICIT:    ^^ force-inlined function cannot be recursive
//CHECK_EXPLICIT:    ^^ recursion detected in call to 'ExplicitDecorated.uv.get', but the callee is force-inlined: its body is expanded at each call site, so a force-inlined function cannot take part in a recursion cycle.
    }
};

[shader("compute")]
[numthreads(1, 1, 1)]
void explicitEntry(uint3 tid : SV_DispatchThreadID)
{
    ExplicitDecorated e;
    g_sink += e.uv.x;
}
