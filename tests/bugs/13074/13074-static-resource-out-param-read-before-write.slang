//TEST:SIMPLE(diag=CHECK,exit-code=0): -O0 -target cpp -entry testMain -stage compute -validate-ir
// The out parameter is read through a `__getAddress`-derived pointer, so this test also
// covers the uninitialized-use analysis's `assumeAddress` alias case: the read must be
// reported as using the uninitialized out parameter.

Texture2D<float4> inputTexture;
RWStructuredBuffer<float4> output;
static Texture2D<float4> cachedTexture;

[noinline]
void readThenReplace(out Texture2D<float4> value)
{
    Texture2D<float4>* address = (Texture2D<float4>*)__getAddress(value);
    output[0] = (*address).Load(int3(0, 0, 0));
//CHECK:                       ^ use of uninitialized out parameter
//CHECK:                       ^ use of uninitialized out parameter 'value'
    value = inputTexture;
}

[numthreads(1, 1, 1)]
void testMain()
{
    readThenReplace(cachedTexture);

    // The invalid read above observes the callee's uninitialized `out` temporary, not the caller's
    // `cachedTexture` value. A normal return copies the assigned whole value back, so the read after
    // the call is valid.
    output[1] = cachedTexture.Load(int3(0, 0, 0));
}
