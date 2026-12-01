//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_AUTO, exit-code=2): -target cpp -entry autoEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_EXPLICIT, exit-code=2): -target cpp -entry explicitEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_MUTUAL, exit-code=2): -target cpp -entry mutualEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_SPIRV, exit-code=2): -target spirv -entry autoEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_MIXED, exit-code=2): -target spirv -entry mixedEntry -stage compute
//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK_NOINLINE, exit-code=2): -target spirv -entry noinlineRecEntry -stage compute

// A force-inlined function's body is expanded at each call site, so a recursion cycle it
// takes part in never terminates the inline fixpoint. CPU codegen otherwise allows
// recursion, so this is diagnosed specifically for force-inlined functions: the
// auto-decorated `Optional<T>` getter in the first case, an explicit `[ForceInline]` in
// the second (which hung the compiler on CPU targets before the diagnosis existed), a
// mutually-recursive pair in the third (exercising the cross-function walk), and the
// non-CPU target in the fourth (the general recursion diagnosis covers it there). The
// last two entries cover the diagnosis's boundary shapes — a cycle passing through an
// undecorated function, and a getter the user opted out of with `[noinline]` — on a
// non-CPU target, where the general recursion diagnosis still applies (E55201). On a
// CPU target these shapes are not diagnosed (verified empirically: the expansion
// terminates at the plain call and the compile reaches the pre-existing bounded
// circularity error), but that outcome is an internal error, which a test must never
// expect.

groupshared float g_sink;

struct AutoDecorated
{
    property Optional<float2> uv
    {
        get { return uv; }
//CHECK_AUTO:        ^^ force-inlined function cannot be recursive
//CHECK_AUTO:        ^^ recursion detected in call to 'AutoDecorated.uv.get', but the callee is force-inlined: its body is expanded at each call site, so a force-inlined function cannot take part in a recursion cycle.
//CHECK_SPIRV:       ^^ recursion not allowed
//CHECK_SPIRV:       ^^ recursion detected in call to 'AutoDecorated.uv.get', but the current code generation target does not allow recursion.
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

struct MutualA
{
    property Optional<float2> first
    {
        get { return theOther(); }
//CHECK_MUTUAL:              ^ force-inlined function cannot be recursive
//CHECK_MUTUAL:              ^ recursion detected in call to 'MutualA.theOther', but the callee is force-inlined: its body is expanded at each call site, so a force-inlined function cannot take part in a recursion cycle.
    }

    [ForceInline]
    Optional<float2> theOther()
    {
        return first;
    }
};

[shader("compute")]
[numthreads(1, 1, 1)]
void mutualEntry(uint3 tid : SV_DispatchThreadID)
{
    MutualA m;
    if (let x = m.first)
    {
        g_sink += x.x;
    }
}

MixedCycle g_mixed;

// An undecorated function inside the cycle: the expansion stops at this plain call,
// so the cycle is safe and must not be diagnosed.
float mixedHelper()
{
    if (let x = g_mixed.uv)
    {
        return x.x;
    }
    return 0;
}

struct MixedCycle
{
    property Optional<float2> uv
    {
        get
        {
            if (mixedHelper() > 0)
//CHECK_MIXED:             ^ recursion not allowed
//CHECK_MIXED:             ^ recursion detected in call to 'mixedHelper', but the current code generation target does not allow recursion.
                return uv;
            return none;
        }
    }
};

[shader("compute")]
[numthreads(1, 1, 1)]
void mixedEntry(uint3 tid : SV_DispatchThreadID)
{
    if (let x = g_mixed.uv)
    {
        g_sink += x.x;
    }
}
//CHECK_MIXED-NOT: force-inlined function cannot be recursive

struct NoInlineRec
{
    property Optional<float2> uv
    {
        [noinline]
        get { return uv; }
//CHECK_NOINLINE:    ^^ recursion not allowed
//CHECK_NOINLINE:    ^^ recursion detected in call to 'NoInlineRec.uv.get', but the current code generation target does not allow recursion.
    }
};

[shader("compute")]
[numthreads(1, 1, 1)]
void noinlineRecEntry(uint3 tid : SV_DispatchThreadID)
{
    NoInlineRec n;
    if (let x = n.uv)
    {
        g_sink += x.x;
    }
}
//CHECK_NOINLINE-NOT: force-inlined function cannot be recursive
