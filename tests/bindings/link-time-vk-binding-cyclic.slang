// A direct self-reference must produce the standard self-definition diagnostic
// before IR lowering can recurse into it. Cycles through several extern constants
// are a separate issue (#14556).

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv-asm -entry main -stage compute

export extern static const int SelfRef = SelfRef + 1;
/*CHECK:
                               ^^^^^^^ the initial-value expression for variable 'SelfRef' depends on the value of the variable itself
*/

[[vk::binding(SelfRef, 1)]]
RWStructuredBuffer<uint> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    result[threadID.x] = threadID.x;
}
