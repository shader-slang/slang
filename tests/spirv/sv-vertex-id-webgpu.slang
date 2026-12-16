//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsMain -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=SPIRV): -stage vertex -entry vsVulkan -target spirv -emit-spirv-directly -capability spv_webgpu

// A module compiled for a WebGPU consumer (declared with `-capability spv_webgpu`)
// cannot use the SPIR-V `DrawParameters` capability: Tint and naga both reject it.
// SV_VertexID lowers to `VertexIndex - BaseVertex`, so it must be diagnosed;
// SV_VulkanVertexID reads the raw index and must stay clean.

// CHECK: error[E36121]
// CHECK: SV_VulkanVertexID

// The NOTs are the first directives so their window is [start-of-input,
// OpMemoryModel], covering the entire OpCapability section regardless of
// capability emission order (see tests/spirv/nonuniform-constant-index-no-leak.slang).
// SPIRV-NOT: OpCapability DrawParameters
// SPIRV-NOT: BuiltIn BaseVertex
// SPIRV: OpMemoryModel
// SPIRV-DAG: BuiltIn VertexIndex

[shader("vertex")]
float4 vsMain(uint vid : SV_VertexID) : SV_Position
{
    return float4(float(vid), 0, 0, 1);
}

[shader("vertex")]
float4 vsVulkan(uint vid : SV_VulkanVertexID) : SV_Position
{
    return float4(float(vid), 0, 0, 1);
}
