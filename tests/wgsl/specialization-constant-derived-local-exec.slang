//TEST(compute):COMPARE_COMPUTE_EX(filecheck-buffer=BUF):-wgpu -compute -shaderobj -output-using-type
//TEST(compute,vulkan):COMPARE_COMPUTE_EX(filecheck-buffer=BUF):-vk -compute -shaderobj -output-using-type

// Runtime companion to specialization-constant-derived-local.slang. `float((1u << kBits) - 1u)`
// and `asfloat(kBits | 1u)` are override-expressions, and both values are read twice, so each is
// bound to a name; each name must be a WGSL `var`, because a `const` initializer cannot hold an
// override-expression. The wgpu lane validates the module through Tint and then runs it; the
// vulkan lane runs the same values through the SPIR-V path to confirm the fix does not change
// the computed results. render-test cannot override a specialization constant, so the defaults
// are used.

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[vk::constant_id(0)]
const uint kBits = 8;

[vk::constant_id(1)]
const uint kF = 0x3F800000u;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float levels = float((1u << kBits) - 1u);
    outputBuffer[tid.x] = uint(levels);
    outputBuffer[tid.x + 1] = uint(levels) / 2u;

    float b = asfloat(kF | 1u);
    outputBuffer[tid.x + 2] = asuint(b);
    outputBuffer[tid.x + 3] = asuint(b * 2.0);
}
// 255, 127, 0x3F800001, 0x40000001
// BUF: {{^}}255{{$}}
// BUF-NEXT: {{^}}127{{$}}
// BUF-NEXT: {{^}}1065353217{{$}}
// BUF-NEXT: {{^}}1073741825{{$}}
