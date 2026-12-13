// THIS IS A GENERATED FILE. DO NOT EDIT!
// Instead, edit extras/test-generators/generate-tests-capabilities-texture-types.py, and
// regenerate this test by running:
//
//     extras/test-generators/generate-tests-capabilities-texture-types.py
//
// Texture types capability test: metal / FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP>
// - Type supported since target version:  None
// - Target version for positive test:     None
// - Target version for negative test:     2.4
//

//DISABLE_TEST:SIMPLE(filecheck=POSITIVE): -restrictive-capability-check -entry fragmentMain -stage fragment -target None
//DISABLE_TEST:COMPARE_COMPUTE(targets=none, filecheck-buffer=POSITIVE_RESULT):
//DISABLE_TEST:COMPARE_RENDER_COMPUTE(targets=none, filecheck-buffer=POSITIVE_RESULT):
//TEST:SIMPLE(diag=NEGATIVE,non-exhaustive): -restrictive-capability-check -entry fragmentMain -stage fragment -target metal -profile metallib_2_4

//TEST_INPUT: ubuffer(data=[0], stride=4):out,name outputBuffer
RWStructuredBuffer<int> outputBuffer;

//TEST_INPUT: Texture2D(size=4, content = one, arrayLength=2):name texHandle
FeedbackTexture2DArray<SAMPLER_FEEDBACK_MIN_MIP> texHandle;

//TEST_INPUT: Sampler(filteringMode=point):name samplerState
SamplerState samplerState;

Texture2DArray<float4> feedbackSamplerInput2DArray;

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
    texHandle.WriteSamplerFeedbackLevel(feedbackSamplerInput2DArray, samplerState, float3(0, 0, 0), float(0));
    ret = 0;
    outputBuffer[0] = 0x12345 + ret;
    return float4(0, 0, 0, 1);
}

[numthreads(4, 1, 1)]
void computeMain()
{
    int ret = 0;
    texHandle.WriteSamplerFeedbackLevel(feedbackSamplerInput2DArray, samplerState, float3(0, 0, 0), float(0));
    ret = 0;
    outputBuffer[0] = 0x12345 + ret;
}
// POSITIVE_RESULT: 12346
