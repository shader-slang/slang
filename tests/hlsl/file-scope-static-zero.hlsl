//TEST:SIMPLE(filecheck=HLSL): -target spirv-asm
//TEST:SIMPLE_EX(filecheck=SLANG): -lang slang tests/hlsl/file-scope-static-zero.hlsl -target spirv-asm

// Invocation zero skips the assignment and reads the initial value (#15003).
// Compile the same shader in both languages. Only HLSL requires a zero store
// before the branch, and both must keep the assignment inside the branch.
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
