//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -entry fragMain -preserve-params -O0

// Preserving this unused push constant makes the pointer definition the first
// instruction in the types section. The emitter must move it after its pointee.
struct MaterialData
{
    uint a;
    uint b;
    uint c;
    uint d;
}

struct PushData
{
    MaterialData* materials;
}

[[vk::push_constant]] ConstantBuffer<PushData> push;

[shader("fragment")]
void fragMain()
{}

// CHECK: OpTypeForwardPointer [[PTR:%[^ ]+]] PhysicalStorageBuffer
// CHECK: [[MATERIAL:%[^ ]+]] = OpTypeStruct %uint %uint %uint %uint
// CHECK: [[PTR]] = OpTypePointer PhysicalStorageBuffer [[MATERIAL]]
// CHECK: OpVariable {{.*}} PushConstant
