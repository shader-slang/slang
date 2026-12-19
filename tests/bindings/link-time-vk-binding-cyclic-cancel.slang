// A direct self-reference that constant folding cancels to a value (CancelRef - CancelRef
// folds to 0) must still produce the standard self-definition diagnostic. The folded value
// keeps no reference, so the diagnostic relies on inspecting the initializer expression
// before folding. Cycles through several extern constants remain a separate issue (#14556).

//DIAGNOSTIC_TEST:SIMPLE(diag=CHECK):-target spirv-asm -entry main -stage compute

export extern static const int CancelRef = CancelRef - CancelRef;
/*CHECK:
                               ^^^^^^^^^ the initial-value expression for variable 'CancelRef' depends on the value of the variable itself
*/

[[vk::binding(CancelRef, 1)]]
RWStructuredBuffer<uint> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void main(uint3 threadID : SV_DispatchThreadID)
{
    result[threadID.x] = threadID.x;
}
