// The C++ prelude has no multisampled texture type, so using a multisampled
// texture on the cpp target is a capability error and not invalid C++ output.
// See #15283.

//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target cpp -entry computeMain -stage compute

Texture2DMS<float> ms;
RWStructuredBuffer<float> output;

[numthreads(1, 1, 1)]
void computeMain()
//CHECK: E36107
{
    output[0] = ms.Load(int2(0, 0), 0);
}
