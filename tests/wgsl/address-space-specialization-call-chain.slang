//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry computeMain -stage compute

// Address-space specialization must visit each function once, not once per call path (#15368).
// `chainN` calls `chain{N-1}` twice with no pointer arguments, so a work list that adds a callee
// once per call site visits `chain0` 2^24 times: this test took several seconds per target before
// the fix and grew 2x per level, while the output stays linear. It now compiles in well under a
// second. The checks pin that every level of the chain is still emitted once.

// WGSL-COUNT-1: fn chain0_{{[0-9]+}}(
// WGSL-COUNT-1: fn chain24_{{[0-9]+}}(
// METAL-COUNT-1: {{^}}uint chain0_{{[0-9]+}}(
// METAL-COUNT-1: {{^}}uint chain24_{{[0-9]+}}(
// GLSL-COUNT-1: {{^}}uint chain0_{{[0-9]+}}(
// GLSL-COUNT-1: {{^}}uint chain24_{{[0-9]+}}(

RWStructuredBuffer<uint> outputBuffer;
groupshared uint gDepth;

uint chain0(uint x) { return x; }
uint chain1(uint x) { return chain0(x) + chain0(x + 1); }
uint chain2(uint x) { return chain1(x) + chain1(x + 1); }
uint chain3(uint x) { return chain2(x) + chain2(x + 1); }
uint chain4(uint x) { return chain3(x) + chain3(x + 1); }
uint chain5(uint x) { return chain4(x) + chain4(x + 1); }
uint chain6(uint x) { return chain5(x) + chain5(x + 1); }
uint chain7(uint x) { return chain6(x) + chain6(x + 1); }
uint chain8(uint x) { return chain7(x) + chain7(x + 1); }
uint chain9(uint x) { return chain8(x) + chain8(x + 1); }
uint chain10(uint x) { return chain9(x) + chain9(x + 1); }
uint chain11(uint x) { return chain10(x) + chain10(x + 1); }
uint chain12(uint x) { return chain11(x) + chain11(x + 1); }
uint chain13(uint x) { return chain12(x) + chain12(x + 1); }
uint chain14(uint x) { return chain13(x) + chain13(x + 1); }
uint chain15(uint x) { return chain14(x) + chain14(x + 1); }
uint chain16(uint x) { return chain15(x) + chain15(x + 1); }
uint chain17(uint x) { return chain16(x) + chain16(x + 1); }
uint chain18(uint x) { return chain17(x) + chain17(x + 1); }
uint chain19(uint x) { return chain18(x) + chain18(x + 1); }
uint chain20(uint x) { return chain19(x) + chain19(x + 1); }
uint chain21(uint x) { return chain20(x) + chain20(x + 1); }
uint chain22(uint x) { return chain21(x) + chain21(x + 1); }
uint chain23(uint x) { return chain22(x) + chain22(x + 1); }
uint chain24(uint x) { return chain23(x) + chain23(x + 1); }

[numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_GroupThreadID)
{
    if (tid.x == 0)
        gDepth = 1;
    GroupMemoryBarrierWithGroupSync();
    outputBuffer[tid.x] = chain24(gDepth);
}
