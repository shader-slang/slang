//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry fragMain -preserve-params -O0

// Preserving this unused push constant makes the pointer definition the first
// instruction in the types section.

// The emitter must move the pointer definition after this pointee type.
struct MaterialData
{
    uint a;
    uint b;
    uint c;
    uint d;
}

// The push constant carries the address of the material data.
struct PushData
{
    MaterialData* materials;
}

[[vk::push_constant]] ConstantBuffer<PushData> push;

[shader("fragment")]
void fragMain()
{}

// CHECK: OpTypeForwardPointer [[PTR:%[^ ]+]] PhysicalStorageBuffer
// CHECK: [[PUSH:%[^ ]+]] = OpTypeStruct [[PTR]]
// CHECK: [[PUSH_PTR:%[^ ]+]] = OpTypePointer PushConstant [[PUSH]]
// CHECK: [[MATERIAL:%[^ ]+]] = OpTypeStruct %uint %uint %uint %uint
// CHECK: [[PTR]] = OpTypePointer PhysicalStorageBuffer [[MATERIAL]]
// CHECK: OpVariable [[PUSH_PTR]] PushConstant
