//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute -O0 -capability SPV_KHR_variable_pointers
//TEST:SIMPLE(filecheck=SPIRV):-target spirv-asm -entry computeMain -stage compute -O0
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK):-output-using-type

// `Outer.innerSum` reads its `this` parameter through a pointer and calls `Inner.sum` on the
// address of the `inner` field. SPIR-V lets an `OpFunctionCall` pointer operand be an access
// chain only for StorageBuffer and Workgroup pointers, and only when variable pointers are
// enabled, so the field address is in Function storage and has to be copied to a temporary
// variable first, whether or not the target enables `SPV_KHR_variable_pointers`.
// HGVM compiles device code in the Slang session that slang-rhi creates for a Vulkan device,
// which enables that extension whenever the device supports it.

struct Inner
{
    uint2 a;
    uint b;
    uint sum() { return a.x + a.y + b; }
}

struct Outer
{
    uint pad;
    Inner inner;
    uint innerSum() { return inner.sum(); }
}

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<uint> outputBuffer;

[numthreads(2, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    Outer o = { tid.x, { uint2(1, 2), 3 + tid.x } };
    outputBuffer[tid.x] = o.innerSum();
}

// SPIRV: %Outer_innerSum = OpFunction
// SPIRV: %[[TEMP:[0-9A-Za-z_]+]] = OpVariable %_ptr_Function_Inner Function
// SPIRV: OpFunctionCall %uint %Inner_sum %[[TEMP]]

// CHECK: 6
// CHECK: 7
