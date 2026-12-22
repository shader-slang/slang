//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL): -target metal -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=GLSL): -target glsl -entry computeMain -stage compute

// Address-space specialization must visit each function once, not once per call path (#15368).
// `chainN` calls `chain{N-1}` twice with no pointer arguments, so a work list that adds a callee
// once per call site visits `chain0` 2^24 times: this test took several seconds per target before
// the fix and grew 2x per level, while the output stays linear. It now compiles in well under a
// second.
//
// The checks pin that every level is defined exactly once, per target. Callees are emitted
// before their callers, so the definitions of chain0..chain24 must appear in order; a CHECK-NOT
// for any chain definition before the first, between each pair and after the last rejects a
// missing level, an extra level and a second copy of any level.

// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain0_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain1_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain2_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain3_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain4_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain5_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain6_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain7_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain8_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain9_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain10_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain11_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain12_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain13_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain14_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain15_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain16_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain17_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain18_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain19_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain20_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain21_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain22_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain23_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_
// WGSL: {{^}}fn chain24_{{[0-9]+}}(
// WGSL-NOT: {{^}}fn chain{{[0-9]+}}_

// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain0_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain1_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain2_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain3_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain4_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain5_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain6_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain7_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain8_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain9_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain10_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain11_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain12_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain13_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain14_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain15_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain16_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain17_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain18_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain19_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain20_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain21_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain22_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain23_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_
// METAL: {{^}}uint chain24_{{[0-9]+}}(
// METAL-NOT: {{^}}uint chain{{[0-9]+}}_

// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain0_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain1_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain2_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain3_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain4_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain5_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain6_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain7_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain8_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain9_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain10_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain11_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain12_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain13_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain14_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain15_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain16_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain17_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain18_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain19_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain20_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain21_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain22_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain23_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_
// GLSL: {{^}}uint chain24_{{[0-9]+}}(
// GLSL-NOT: {{^}}uint chain{{[0-9]+}}_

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
