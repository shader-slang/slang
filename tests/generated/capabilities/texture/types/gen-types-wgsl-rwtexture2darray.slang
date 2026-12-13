// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-tests-capabilities-texture-types.py, and
// regenerate this test by running:
//
//     extras/test-generators/generate-tests-capabilities-texture-types.py
//
// Texture types capability test: wgsl / RWTexture2DArray<float4>
// - Type supported since target version:  1.0
// - Target version for positive test:     1.0
// - Target version for negative test:     None
//

// Runtime tests disabled, see https://github.com/shader-slang/slang-rhi/issues/1028
//TEST:SIMPLE(filecheck=POSITIVE): -restrictive-capability-check -entry fragmentMain -stage fragment -target wgsl
//DISABLE_TEST:COMPARE_COMPUTE(targets=wgpu, filecheck-buffer=POSITIVE_RESULT): -render-feature texture-formats-tier2
//DISABLE_TEST:COMPARE_RENDER_COMPUTE(targets=wgpu, filecheck-buffer=POSITIVE_RESULT): -render-feature texture-formats-tier2
//DISABLE_TEST:SIMPLE(diag=NEGATIVE,non-exhaustive): -restrictive-capability-check -entry fragmentMain -stage fragment -target None

//TEST_INPUT: ubuffer(data=[0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

//TEST_INPUT: RWTexture2D(mipMaps=1, size=4, content = one, arrayLength=2):name texHandle
RWTexture2DArray<float4> texHandle;

cbuffer Uniforms
{
    float4x4 modelViewProjection;
}

struct AssembledVertex
{
    float3 position;
    float3 color;
    float2 uv;
};

struct VertexStageInput
{
    AssembledVertex assembledVertex : A;
};

struct VertexStageOutput
{
    float4 sv_position : SV_Position;
};

[shader("vertex")]
VertexStageOutput vertexMain(VertexStageInput input)
{
    VertexStageOutput output;
    output.sv_position = mul(modelViewProjection, float4(input.assembledVertex.position, 1.0));
    return output;
}

[shader("fragment")]
float4 fragmentMain() : SV_Target
{
// POSITIVE-NOT: {{(error|warning).*}}:
// POSITIVE-LABEL: fragmentMain
// POSITIVE-NOT: {{(error|warning).*}}:

//NEGATIVE: error

    int ret = 0;
    ret = int((texHandle.Load(int3(0, 0, 0))).x);
    outputBuffer[0] = 0x12345 + ret;
    return float4(0, 0, 0, 1);
}

[numthreads(4, 1, 1)]
void computeMain()
{
    int ret = 0;
    ret = int((texHandle.Load(int3(0, 0, 0))).x);
    outputBuffer[0] = 0x12345 + ret;
}
// POSITIVE_RESULT: 12346
