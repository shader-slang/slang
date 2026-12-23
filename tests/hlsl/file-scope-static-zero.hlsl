//TEST:SIMPLE(filecheck=HLSL): -target spirv-asm
//TEST:SIMPLE_EX(filecheck=SLANG): -lang slang tests/hlsl/file-scope-static-zero.hlsl -target spirv-asm

// Invocation zero skips the assignment and reads the initial value (#15003).
// In HLSL mode we emit a zero store before the branch. In Slang mode we leave
// `value` uninitialized. Both modes retain the conditional write of 7.
static uint value;
RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    if (tid.x != 0)
        value = 7;
    outputBuffer[tid.x] = value;
}

// HLSL: OpStore %value %uint_0
// HLSL: OpBranchConditional
// HLSL: OpStore %value %uint_7
// SLANG-NOT: OpStore %value %uint_0
// SLANG: OpBranchConditional
// SLANG: OpStore %value %uint_7
