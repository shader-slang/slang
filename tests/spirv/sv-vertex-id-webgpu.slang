//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsMain -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsInstance -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsDraw -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsStartVertex -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsStartInstance -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -stage vertex -entry vsAsm -target spirv -emit-spirv-directly -capability spv_webgpu
//TEST:SIMPLE(filecheck=SPIRV): -stage vertex -entry vsVulkan -target spirv -emit-spirv-directly -capability spv_webgpu

// A module compiled for a WebGPU consumer (declared with `-capability spv_webgpu`)
// cannot use the SPIR-V `DrawParameters` capability: Tint and naga both reject it.
// The first six entry points are rejected with E36121, one per DrawParameters
// producer path (SV_VertexID, SV_InstanceID, SV_DrawIndex,
// SV_StartVertexLocation, SV_StartInstanceLocation, spirv_asm);
// SV_VulkanVertexID reads the raw index and must stay clean.

// CHECK: error[E36121]
// The error message must name SV_VulkanVertexID as the alternative.
// CHECK: SV_VulkanVertexID

// The OpCapability NOT precedes the first positive match, so its window is
// [start-of-input, OpMemoryModel] — the whole OpCapability section, which
// precedes OpMemoryModel (see tests/spirv/nonuniform-constant-index-no-leak.slang).
// SPIRV-NOT: OpCapability DrawParameters
// SPIRV: OpMemoryModel
// The BuiltIn NOT trails the last positive match, so its window covers the
// annotations section (OpDecorate builtins appear after OpMemoryModel) through EOF.
// SPIRV-DAG: BuiltIn VertexIndex
// SPIRV-NOT: BuiltIn BaseVertex

[shader("vertex")]
float4 vsMain(uint vid : SV_VertexID) : SV_Position
{
    return float4(float(vid), 0, 0, 1);
}

[shader("vertex")]
float4 vsInstance(uint iid : SV_InstanceID) : SV_Position
{
    return float4(float(iid), 0, 0, 1);
}

[shader("vertex")]
float4 vsDraw(uint d : SV_DrawIndex) : SV_Position
{
    return float4(float(d), 0, 0, 1);
}

[shader("vertex")]
float4 vsStartVertex(uint bv : SV_StartVertexLocation) : SV_Position
{
    return float4(float(bv), 0, 0, 1);
}

[shader("vertex")]
float4 vsStartInstance(uint bi : SV_StartInstanceLocation) : SV_Position
{
    return float4(float(bi), 0, 0, 1);
}

[shader("vertex")]
float4 vsAsm() : SV_Position
{
    return spirv_asm
    {
        OpCapability DrawParameters;
        result : $$float4 = OpConstantNull $$float4;
    };
}

[shader("vertex")]
float4 vsVulkan(uint vid : SV_VulkanVertexID) : SV_Position
{
    return float4(float(vid), 0, 0, 1);
}
