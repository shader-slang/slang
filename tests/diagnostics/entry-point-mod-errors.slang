// Test to check if we emit a warning when unhandled modifiers are applied to
// entry point parameters.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -entry computeMain -target cuda
// TODO(#14959): Remove `no-downstream-validation` when the Metal output compiles. The Metal compiler
// rejects the kernel, because the parameter `test4` with `packoffset` goes into a `[[stage_in]]`
// struct: "invalid type 'computeInput_0' of input declaration with attribute 'stage_in'".
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -entry computeMain -target metal
//TEST:SIMPLE(diag=CHECK,exit-code=0): -entry computeMain -target cpp
// `[[vk::binding]]` is only honored on Khronos/WGPU targets, so on D3D the
// "ignored modifier" diagnostic must still fire for it (alongside push_constant,
// register, and packoffset, which are unsupported on every target's entry point).
// We use `-target hlsl` rather than `-target dxil` so the check does not depend on
// a downstream DXC being installed.
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3502: 'computeMain': input parameter 'test4_0' missing semantics, expected one of 'SV_GroupID', 'SV_GroupThreadID', 'SV_DispatchThreadID', or 'SV_GroupIndex'
//TEST:SIMPLE(diag=CHECK,exit-code=0,no-downstream-validation): -entry computeMain -target hlsl
[shader("compute")]
[numthreads(1,1,1)]
void computeMain(
    [[vk::binding(5, 4)]] RWStructuredBuffer<uint> test1,
//CHECK:                                           ^^^^^ modifier on entry point parameter is unsupported
//CHECK:                                           ^^^^^ attribute '[[vk::binding(...)]]' on parameter 'test1' is unsupported on entry point parameters and will be ignored
    [[vk::push_constant]] RWStructuredBuffer<float> test2,
//CHECK:                                            ^^^^^ modifier on entry point parameter is unsupported
//CHECK:                                            ^^^^^ attribute '[[vk::push_constant]]' on parameter 'test2' is unsupported on entry point parameters and will be ignored
    RWStructuredBuffer<float> test3 : register(r0),
//CHECK:                      ^^^^^ modifier on entry point parameter is unsupported
//CHECK:                      ^^^^^ keyword 'register' on parameter 'test3' is unsupported on entry point parameters and will be ignored
    float test4 : packoffset(c4),
//CHECK:  ^^^^^ modifier on entry point parameter is unsupported
//CHECK:  ^^^^^ keyword 'packoffset' on parameter 'test4' is unsupported on entry point parameters and will be ignored
    RWStructuredBuffer<float> output
)
{
    output[0] = test2[0];
}
