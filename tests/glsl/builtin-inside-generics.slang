//TEST:SIMPLE(filecheck=CHECK_SPIRV): -entry main -stage compute -target spirv
//TEST:SIMPLE(filecheck=CHECK_GLSL): -entry main -stage compute -target glsl
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3004: undeclared identifier 'WaveGetLaneIndex'
//TEST:SIMPLE(filecheck=CHECK_HLSL,no-downstream-validation): -entry main -stage compute -target hlsl
//TEST:SIMPLE(filecheck=CHECK_METAL): -entry main -stage compute -target metal
// TODO(#13914): Remove `no-downstream-validation` when #13914 is fixed.
// WGSL has no `i64`, and Tint rejects the emitted type.
//TEST:SIMPLE(filecheck=CHECK_WGSL,no-downstream-validation): -entry main -stage compute -target wgsl

import glsl;

RWStructuredBuffer<uint> outputBuffer;

T getGlobalInvocationID<T: IInteger>(T value)
{
    return T(gl_GlobalInvocationID.x) + value;
}

T getWaveLaneIndex<T: IInteger>(T value)
{
    return T(WaveGetLaneIndex()) + value;
}

// CHECK_SPIRV-DAG: GlobalInvocationId
// CHECK_SPIRV-DAG: SubgroupLocalInvocationId

// CHECK_GLSL-DAG: gl_GlobalInvocationID
// CHECK_GLSL-DAG: gl_SubgroupInvocationID

// CHECK_HLSL-DAG: WaveGetLaneIndex()
// CHECK_HLSL-DAG: SV_DispatchThreadID

// CHECK_METAL-DAG: thread_position_in_grid
// CHECK_METAL-DAG: thread_index_in_simdgroup

// CHECK_WGSL-DAG: global_invocation_id
// CHECK_WGSL-DAG: subgroup_invocation_id

[shader("compute")]
void main()
{
    outputBuffer[0U] = getGlobalInvocationID(0U);
    outputBuffer[1U] = getWaveLaneIndex(0U);
}


