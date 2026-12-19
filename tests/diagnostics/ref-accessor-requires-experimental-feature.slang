// `ref` accessors are a core-module mechanism: a definition desugars into a
// function that returns a reference, which most targets cannot express, so
// user code that defines one can produce invalid SPIR-V/HLSL (issue #9636).
// They are gated behind '-experimental-feature'. Accessors without a body (the
// intrinsic form used by the core and standard modules) are unaffected.
//
//TEST:SIMPLE(diag=CHECK):

RWStructuredBuffer<int> outputBuffer;

// A body-bearing property `ref` accessor: exercises the feature gate.
struct Test
{
    int val;

    property prop : int
    {
        ref() { return val; }
//CHECK:^^^ `ref` accessor definitions require '-experimental-feature'
//CHECK:^^^ `ref` accessor definitions are rejected in user code unless '-experimental-feature' is enabled.
    }
}

// The same applies to a `__subscript` written with a ref accessor.
struct SubscriptTest
{
    int data[4];

    __subscript(int i) -> int
    {
        get { return data[i]; }
        [mutating] ref { return data[i]; }
//CHECK:           ^^^ `ref` accessor definitions require '-experimental-feature'
//CHECK:           ^^^ `ref` accessor definitions are rejected in user code unless '-experimental-feature' is enabled.
    }
}

// A body-less `ref` declaration (the intrinsic form used by core and standard
// modules) is exempt from the gate; it is never called here.
struct BodylessRef
{
    int data[4];

    __subscript(int i) -> int
    {
        ref;
    }
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    Test obj = { int(id.x) };
    ++obj.prop;
    outputBuffer[id.x] = obj.val;
}
