//TEST:SIMPLE(diag=READ,exit-code=0): -target hlsl -entry main
//TEST:SIMPLE(diag=WRITE,exit-code=2): -target hlsl -entry main -DTEST_WRITE
//TEST:SIMPLE(diag=READ,exit-code=0): -target hlsl -entry main -DSIZED
//TEST:SIMPLE(diag=WRITE,exit-code=2): -target hlsl -entry main -DSIZED -DTEST_WRITE

// Sized and unsized structured buffers should handle float indices the same way.
// Reads warn about conversion to int, and writes through a float index are rejected.
// The writes in the read cases check that signed and unsigned integer indices remain writable.
#ifdef SIZED
StructuredBuffer<uint> input;
RWStructuredBuffer<uint> output;
#else
__UnsizedStructuredBuffer<uint> input;
__UnsizedRWStructuredBuffer<uint> output;
#endif

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    float index = float(tid.x);
#ifdef TEST_WRITE
    output[index] = 42;
//WRITE:   ^^^^^ E30081
//WRITE:   ^^^^^ implicit conversion from 'float' to 'int' is not recommended
//WRITE:          ^ E30011
//WRITE:          ^ left of '=' is not an l-value.
#else
    output[int(tid.y)] = input[index];
//READ:                        ^^^^^ E30081
//READ:                        ^^^^^ implicit conversion from 'float' to 'int' is not recommended
    output[tid.z] += output[index];
//READ:                     ^^^^^ E30081
//READ:                     ^^^^^ implicit conversion from 'float' to 'int' is not recommended
#endif
}
