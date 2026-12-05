//TEST:SIMPLE(filecheck=CHECK_FP16):-target spirv-asm -profile spirv_1_6 -entry computeMainFP16 -experimental-feature
//TEST:SIMPLE(filecheck=CHECK_FP16_VAL):-target spirv -profile spirv_1_6 -entry computeMainFP16 -experimental-feature -capability spvVariablePointersKHR -validate-with-downstream-compiler
//TEST:SIMPLE(filecheck=CHECK_FP32):-target spirv-asm -profile spirv_1_6 -entry computeMainFP32 -experimental-feature
//TEST:SIMPLE(filecheck=CHECK_FP32_VAL):-target spirv -profile spirv_1_6 -entry computeMainFP32 -experimental-feature -capability spvVariablePointersKHR -validate-with-downstream-compiler
//
// CHECK_FP16-DAG: OpCooperativeVectorMatrixMulNV
// CHECK_FP16-DAG: OpCooperativeVectorMatrixMulAddNV
// CHECK_FP16-DAG: OpCooperativeVectorOuterProductAccumulateNV {{.*}} %int_3 %int_0 %uint_0
// CHECK_FP16-DAG: OpCooperativeVectorReduceSumAccumulateNV
// CHECK_FP16_VAL: result code = 0
//
// CHECK_FP32-DAG: OpCooperativeVectorMatrixMulNV
// CHECK_FP32-DAG: OpCooperativeVectorMatrixMulAddNV
// CHECK_FP32-DAG: OpCooperativeVectorOuterProductAccumulateNV {{.*}} %int_3 %int_1 %uint_0
// CHECK_FP32-DAG: OpFConvert
// CHECK_FP32-DAG: OpCooperativeVectorReduceSumAccumulateNV
// CHECK_FP32_VAL: result code = 0

import slang.neural;

static const int inputSize = 8;
static const int outputSize = 16;
static const int secondLayerOffset = 160;
static const int layerOutputStride = outputSize + inputSize;
static const int batchSize = 4;

uniform half* parameters;
uniform half* gradientsFP16;
uniform float* gradientsFP32;
uniform void* firstWeightGradient;
uniform void* secondWeightGradient;

uniform float* refParameters;
uniform float* refGradients;

StructuredBuffer<float> batchInputs;
StructuredBuffer<float> batchOutputGradients;
RWStructuredBuffer<float> output;

typealias CoopInput = CoopVecVector<inputSize>;
typealias CoopOutput = CoopVecVector<outputSize>;
typealias RefInput = InlineVector<float, inputSize>;
typealias RefOutput = InlineVector<float, outputSize>;

[Differentiable]
CoopOutput evaluateCoopVec<GradT, let HasBias : bool>(
    CoopInput input,
    CoopVecLayerAddress<GradT> layerParams)
    where GradT : __BuiltinFloatingPointType
{
    let layer = FFLayer<half, CoopInput, CoopOutput, LinearLayout, IdentityActivation<half>, HasBias>();
    return layer.eval(input, layerParams);
}

[Differentiable]
RefOutput evaluateInline<let HasBias : bool>(
    RefInput input,
    PointerAddress<float> layerParams)
{
    let layer = FFLayer<float, RefInput, RefOutput, LinearLayout, IdentityActivation<float>, HasBias>();
    return layer.eval(input, layerParams);
}

void runCoopVecLayer<GradT, let HasBias : bool>(
    uint batchIndex,
    int layerIndex,
    int offset,
    GradT* linearGradients,
    void* weightGradient)
    where GradT : __BuiltinFloatingPointType
{
    uint inputBase = (batchIndex * 2 + layerIndex) * inputSize;
    uint dyBase = (batchIndex * 2 + layerIndex) * outputSize;
    uint outputBase = (batchIndex * 2 + layerIndex) * layerOutputStride;

    CoopInput x;
    for (int i = 0; i < inputSize; ++i)
        x[i] = half(batchInputs[inputBase + i]);

    CoopOutput dy;
    for (int i = 0; i < outputSize; ++i)
        dy[i] = half(batchOutputGradients[dyBase + i]);

    let params = CoopVecLayerAddress<GradT>(parameters + offset);
    let grad = CoopVecLayerGradientAddress<GradT>(linearGradients + offset, weightGradient);
    var inputPair = diffPair(x);
    let y = evaluateCoopVec<GradT, HasBias>(x, params);
    let paramPair = DifferentialPtrPair<CoopVecLayerAddress<GradT>>(params, grad);
    bwd_diff(evaluateCoopVec<GradT, HasBias>)(inputPair, paramPair, dy);

    for (int i = 0; i < outputSize; ++i)
        output[outputBase + i] = float(y[i]);
    for (int i = 0; i < inputSize; ++i)
        output[outputBase + outputSize + i] = float(inputPair.d[i]);
}

void runInlineLayer<let HasBias : bool>(uint batchIndex, int layerIndex, int offset)
{
    uint inputBase = (batchIndex * 2 + layerIndex) * inputSize;
    uint dyBase = (batchIndex * 2 + layerIndex) * outputSize;
    uint outputBase = (batchIndex * 2 + layerIndex) * layerOutputStride;

    RefInput x;
    for (int i = 0; i < inputSize; ++i)
        x[i] = float(half(batchInputs[inputBase + i]));

    RefOutput dy;
    for (int i = 0; i < outputSize; ++i)
        dy[i] = float(half(batchOutputGradients[dyBase + i]));

    let params = PointerAddress<float>(refParameters + offset);
    let grad = PointerAddress<float>(refGradients + offset);
    var inputPair = diffPair(x);
    let y = evaluateInline<HasBias>(x, params);
    let paramPair = DifferentialPtrPair<PointerAddress<float>>(params, grad);
    bwd_diff(evaluateInline<HasBias>)(inputPair, paramPair, dy);

    for (int i = 0; i < outputSize; ++i)
        output[outputBase + i] = y[i];
    for (int i = 0; i < inputSize; ++i)
        output[outputBase + outputSize + i] = inputPair.d[i];
}

[shader("compute")]
[numthreads(batchSize, 1, 1)]
void computeMainFP16(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint batchIndex = dispatchThreadID.x;
    runCoopVecLayer<half, true>(batchIndex, 0, 0, gradientsFP16, firstWeightGradient);
    runCoopVecLayer<half, false>(batchIndex, 1, secondLayerOffset, gradientsFP16, secondWeightGradient);
}

[shader("compute")]
[numthreads(batchSize, 1, 1)]
void computeMainFP32(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint batchIndex = dispatchThreadID.x;
    runCoopVecLayer<float, true>(batchIndex, 0, 0, gradientsFP32, firstWeightGradient);
    runCoopVecLayer<float, false>(batchIndex, 1, secondLayerOffset, gradientsFP32, secondWeightGradient);
}

[shader("compute")]
[numthreads(batchSize, 1, 1)]
void computeReferenceInline(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint batchIndex = dispatchThreadID.x;
    runInlineLayer<true>(batchIndex, 0, 0);
    runInlineLayer<false>(batchIndex, 1, secondLayerOffset);
}
