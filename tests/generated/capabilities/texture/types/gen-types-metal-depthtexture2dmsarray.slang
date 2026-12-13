// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-tests-capabilities-texture-types.py, and
// regenerate this test by running:
//
//     extras/test-generators/generate-tests-capabilities-texture-types.py
//
// Texture types capability test: metal / DepthTexture2DMSArray
// - Type supported since target version:  2.0
// - Target version for positive test:     2.3
// - Target version for negative test:     None
//

// Runtime tests disabled, see https://github.com/shader-slang/slang/issues/14974
//TEST:SIMPLE(filecheck=POSITIVE): -restrictive-capability-check -entry fragmentMain -stage fragment -target metal -profile metallib_2_3
//DISABLE_TEST:COMPARE_COMPUTE(targets=metal, filecheck-buffer=POSITIVE_RESULT):
//DISABLE_TEST:COMPARE_RENDER_COMPUTE(targets=metal, filecheck-buffer=POSITIVE_RESULT):
//DISABLE_TEST:SIMPLE(diag=NEGATIVE,non-exhaustive): -restrictive-capability-check -entry fragmentMain -stage fragment -target None

//TEST_INPUT: ubuffer(data=[0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

//TEST_INPUT: Texture2D(format=D32Float, size=4, content = one, sampleCount = four, arrayLength=2):name texHandle
DepthTexture2DMSArray texHandle;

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
    ret = int((texHandle.Load(int3(0, 0, 0), 0)).x);
    outputBuffer[0] = 0x12345 + ret;
    return float4(0, 0, 0, 1);
}

[numthreads(4, 1, 1)]
void computeMain()
{
    int ret = 0;
    ret = int((texHandle.Load(int3(0, 0, 0), 0)).x);
    outputBuffer[0] = 0x12345 + ret;
}
// POSITIVE_RESULT: 12346
