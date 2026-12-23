// Non-constant arguments must be diagnosed instead of silently using binding 0.
// Both modifier checking and layout validate the attribute, so errors repeat.

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv-asm -entry main -stage compute

int f()
{
    return 3;
}

[[vk::binding(f(), 1)]]
/*CHECK:
               ^ expression does not evaluate to a compile-time constant
               ^ expression does not evaluate to a compile-time constant
*/
RWStructuredBuffer<uint> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    result[threadID.x] = threadID.x;
}
