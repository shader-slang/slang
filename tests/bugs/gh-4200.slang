//TEST:SIMPLE(filecheck=CHECK_SPV): -target spirv -emit-spirv-directly -entry computeMain -stage compute
// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3120: invalid type for index - index must be a scalar, or a vector with the correct number of dimensions
//TEST:SIMPLE(filecheck=CHECK_HLSL,no-downstream-validation): -target hlsl -entry computeMain -stage compute

//CHECK_SPV: OpEntryPoint
//CHECK_HLSL: computeMain

Texture2DMS<uint4> Src : register(t1);
RWBuffer<uint4>    Dst : register(u2);

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
// CHECK_SPV: Sample %int_0
// CHECK_HLSL: [{{.*}}1{{.*}}]
    Dst[0] = Src[int2(1)];
}