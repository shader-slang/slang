#include "core/slang-basic.h"
#include "core/slang-math.h"
#include "gfx-test-util.h"
#include "slang-rhi/shader-cursor.h"
#include "unit-test/slang-unit-test.h"

#include <array>
#include <cmath>
#include <vector>

using namespace rhi;

namespace gfx_test
{
namespace
{
constexpr int kCoopVecInputSize = 8;
constexpr int kCoopVecOutputSize = 16;
constexpr int kCoopVecSecondLayerOffset = 160;
constexpr int kCoopVecWeightCount = kCoopVecInputSize * kCoopVecOutputSize;
constexpr int kCoopVecParamCount = kCoopVecSecondLayerOffset + kCoopVecWeightCount;
constexpr int kCoopVecBatchSize = 4;
constexpr int kCoopVecLayerOutputStride = kCoopVecOutputSize + kCoopVecInputSize;
constexpr int kCoopVecTotalOutputCount = kCoopVecBatchSize * 2 * kCoopVecLayerOutputStride;

ComPtr<IBuffer> createCoopVecBuffer(IDevice* device, size_t size, const void* data)
{
    BufferDesc desc = {};
    desc.size = size;
    desc.usage = BufferUsage::UnorderedAccess | BufferUsage::ShaderResource |
                 BufferUsage::CopySource | BufferUsage::CopyDestination;
    desc.defaultState = ResourceState::UnorderedAccess;
    ComPtr<IBuffer> buffer;
    GFX_CHECK_CALL_ABORT(device->createBuffer(desc, data, buffer.writeRef()));
    return buffer;
}

ComPtr<IComputePipeline> createCoopVecPipeline(IDevice* device, const char* entryPoint)
{
    ComPtr<IShaderProgram> program;
    slang::ProgramLayout* reflection = nullptr;
    GFX_CHECK_CALL_ABORT(
        loadComputeProgram(device, program, "coopvec-fflayer", entryPoint, reflection));
    ComputePipelineDesc pipelineDesc = {};
    pipelineDesc.program = program.get();
    ComPtr<IComputePipeline> pipeline;
    GFX_CHECK_CALL_ABORT(device->createComputePipeline(pipelineDesc, pipeline.writeRef()));
    return pipeline;
}

template<typename T>
std::vector<T> readBackVector(IDevice* device, IBuffer* buffer, size_t count)
{
    ComPtr<ISlangBlob> blob;
    GFX_CHECK_CALL_ABORT(device->readBuffer(buffer, 0, count * sizeof(T), blob.writeRef()));
    SLANG_CHECK_ABORT(blob->getBufferSize() == count * sizeof(T));
    std::vector<T> result(count);
    memcpy(result.data(), blob->getBufferPointer(), count * sizeof(T));
    return result;
}

bool supportsFP16TrainingMatMul(IDevice* device)
{
    uint32_t propCount = 0;
    if (SLANG_FAILED(device->getCooperativeVectorProperties(nullptr, &propCount)) || propCount == 0)
    {
        return false;
    }
    std::vector<CooperativeVectorProperties> props(propCount);
    if (SLANG_FAILED(device->getCooperativeVectorProperties(props.data(), &propCount)))
    {
        return false;
    }
    for (const auto& p : props)
    {
        if (p.inputType == CooperativeVectorComponentType::Float16 &&
            p.inputInterpretation == CooperativeVectorComponentType::Float16 &&
            p.matrixInterpretation == CooperativeVectorComponentType::Float16 &&
            p.biasInterpretation == CooperativeVectorComponentType::Float16 &&
            p.resultType == CooperativeVectorComponentType::Float16 && p.transpose)
        {
            return true;
        }
    }
    return false;
}

struct ReferenceRunResult
{
    std::vector<float> outputs;
    std::vector<float> gradients;
};

ReferenceRunResult runInlineVectorReference(
    IDevice* device,
    IComputePipeline* refPipeline,
    const std::array<float, kCoopVecParamCount>& paramsFloat,
    IBuffer* batchInputBuffer,
    IBuffer* batchDyBuffer)
{
    const std::array<float, kCoopVecParamCount> zeroGradients = {};
    auto refParamBuffer = createCoopVecBuffer(device, sizeof(paramsFloat), paramsFloat.data());
    auto refGradBuffer = createCoopVecBuffer(device, sizeof(zeroGradients), zeroGradients.data());
    auto refOutputBuffer =
        createCoopVecBuffer(device, kCoopVecTotalOutputCount * sizeof(float), nullptr);

    auto queue = device->getQueue(QueueType::Graphics);
    auto commands = queue->createCommandEncoder();
    auto pass = commands->beginComputePass();
    ShaderCursor root(pass->bindPipeline(refPipeline));
    GFX_CHECK_CALL_ABORT(root["refParameters"].setData(refParamBuffer->getDeviceAddress()));
    GFX_CHECK_CALL_ABORT(root["refGradients"].setData(refGradBuffer->getDeviceAddress()));
    GFX_CHECK_CALL_ABORT(root["batchInputs"].setBinding(batchInputBuffer));
    GFX_CHECK_CALL_ABORT(root["batchOutputGradients"].setBinding(batchDyBuffer));
    GFX_CHECK_CALL_ABORT(root["output"].setBinding(refOutputBuffer));
    pass->dispatchCompute(1, 1, 1);
    pass->end();
    GFX_CHECK_CALL_ABORT(queue->submit(commands->finish()));
    GFX_CHECK_CALL_ABORT(queue->waitOnHost());

    ReferenceRunResult result;
    result.outputs = readBackVector<float>(device, refOutputBuffer, kCoopVecTotalOutputCount);
    result.gradients = readBackVector<float>(device, refGradBuffer, kCoopVecParamCount);
    return result;
}

void checkFloatArraysClose(
    const std::vector<float>& actual,
    const std::vector<float>& expected,
    float tolerance)
{
    SLANG_CHECK_ABORT(actual.size() == expected.size());
    for (size_t i = 0; i < actual.size(); ++i)
    {
        float diff = std::fabs(actual[i] - expected[i]);
        SLANG_CHECK(diff <= tolerance);
    }
}
} // namespace

SLANG_UNIT_TEST(neuralCoopVecVulkan, Vulkan)
{
    if (!deviceTypeInEnabledApis(DeviceType::Vulkan, unitTestContext->enabledApis))
    {
        SLANG_IGNORE_TEST;
    }

    const char* searchPaths[] = {"tests/neural", "../../tests/neural"};
    slang::CompilerOptionEntry experimental = {};
    experimental.name = slang::CompilerOptionName::ExperimentalFeature;
    experimental.value.intValue0 = 1;
    DeviceDesc deviceDesc = {};
    deviceDesc.deviceType = DeviceType::Vulkan;
    deviceDesc.slang.slangGlobalSession = unitTestContext->slangGlobalSession;
    deviceDesc.slang.targetProfile = "spirv_1_6";
    deviceDesc.slang.searchPaths = searchPaths;
    deviceDesc.slang.searchPathCount = SLANG_COUNT_OF(searchPaths);
    deviceDesc.slang.compilerOptionEntries = &experimental;
    deviceDesc.slang.compilerOptionEntryCount = 1;
    auto device = getRHI()->createDevice(deviceDesc);
    if (!device || !device->hasCapability(Capability::spvCooperativeVectorTrainingNV) ||
        !device->hasCapability(Capability::spvAtomicFloat32AddEXT) ||
        !supportsFP16TrainingMatMul(device))
    {
        SLANG_IGNORE_TEST;
    }

    auto fp16Pipeline = createCoopVecPipeline(device, "computeMainFP16");
    auto fp32Pipeline = createCoopVecPipeline(device, "computeMainFP32");
    auto refPipeline = createCoopVecPipeline(device, "computeReferenceInline");

    // Prepare exact-FP16 parameters for two layers (layer 0 with bias, layer 1 without bias).
    std::array<uint16_t, kCoopVecParamCount> paramsHalf = {};
    std::array<float, kCoopVecParamCount> paramsFloat = {};
    for (int layer = 0; layer < 2; ++layer)
    {
        int offset = layer * kCoopVecSecondLayerOffset;
        for (int row = 0; row < kCoopVecOutputSize; ++row)
        {
            if (layer == 0)
            {
                float bias = float(row - 4) * 0.5f;
                paramsHalf[kCoopVecWeightCount + row] = Slang::FloatToHalf(bias);
                paramsFloat[kCoopVecWeightCount + row] =
                    Slang::HalfToFloat(paramsHalf[kCoopVecWeightCount + row]);
            }
            for (int col = 0; col < kCoopVecInputSize; ++col)
            {
                float weight = float((row + 2 * col + layer) % 5 - 2) * 0.5f;
                int index = offset + row * kCoopVecInputSize + col;
                paramsHalf[index] = Slang::FloatToHalf(weight);
                paramsFloat[index] = Slang::HalfToFloat(paramsHalf[index]);
            }
        }
    }
    auto parameterBuffer = createCoopVecBuffer(device, sizeof(paramsHalf), paramsHalf.data());
    auto queue = device->getQueue(QueueType::Graphics);

    // -------------------------------------------------------------------------
    // Case 1: Multi-thread FP16 gradient accumulation compared directly against
    //         InlineVector<float> running the exact same FFLayer on GPU.
    // -------------------------------------------------------------------------
    {
        std::array<float, kCoopVecBatchSize * 2 * kCoopVecInputSize> batchInputs = {};
        std::array<float, kCoopVecBatchSize * 2 * kCoopVecOutputSize> batchDy = {};
        for (int b = 0; b < kCoopVecBatchSize; ++b)
        {
            for (int layer = 0; layer < 2; ++layer)
            {
                int inBase = (b * 2 + layer) * kCoopVecInputSize;
                int dyBase = (b * 2 + layer) * kCoopVecOutputSize;
                for (int col = 0; col < kCoopVecInputSize; ++col)
                {
                    batchInputs[inBase + col] = float(((col + b + layer) % 4) + 1) * 0.5f;
                }
                for (int row = 0; row < kCoopVecOutputSize; ++row)
                {
                    batchDy[dyBase + row] = float(((row + b) % 3) - 1) * 0.5f;
                }
            }
        }

        auto batchInputBuffer =
            createCoopVecBuffer(device, sizeof(batchInputs), batchInputs.data());
        auto batchDyBuffer = createCoopVecBuffer(device, sizeof(batchDy), batchDy.data());

        auto reference = runInlineVectorReference(
            device,
            refPipeline,
            paramsFloat,
            batchInputBuffer,
            batchDyBuffer);

        constexpr auto fp16 = CooperativeVectorComponentType::Float16;
        constexpr auto trainingOptimal = CooperativeVectorMatrixLayout::TrainingOptimal;
        CooperativeVectorMatrixDesc scratchDesc = {};
        scratchDesc.rowCount = kCoopVecOutputSize;
        scratchDesc.colCount = kCoopVecInputSize;
        scratchDesc.componentType = fp16;
        scratchDesc.layout = trainingOptimal;
        GFX_CHECK_CALL_ABORT(device->getCooperativeVectorMatrixSize(
            kCoopVecOutputSize,
            kCoopVecInputSize,
            fp16,
            trainingOptimal,
            0,
            &scratchDesc.size));

        const std::array<uint16_t, kCoopVecParamCount> zeroGradients = {};
        const std::vector<uint8_t> zeroScratch(scratchDesc.size);
        auto gradientBuffer =
            createCoopVecBuffer(device, sizeof(zeroGradients), zeroGradients.data());
        auto firstScratch = createCoopVecBuffer(device, zeroScratch.size(), zeroScratch.data());
        auto secondScratch = createCoopVecBuffer(device, zeroScratch.size(), zeroScratch.data());
        auto outputBuffer =
            createCoopVecBuffer(device, kCoopVecTotalOutputCount * sizeof(float), nullptr);

        auto commands = queue->createCommandEncoder();
        auto pass = commands->beginComputePass();
        ShaderCursor root(pass->bindPipeline(fp16Pipeline));
        GFX_CHECK_CALL_ABORT(root["parameters"].setData(parameterBuffer->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["gradientsFP16"].setData(gradientBuffer->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["firstWeightGradient"].setData(firstScratch->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(
            root["secondWeightGradient"].setData(secondScratch->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["batchInputs"].setBinding(batchInputBuffer));
        GFX_CHECK_CALL_ABORT(root["batchOutputGradients"].setBinding(batchDyBuffer));
        GFX_CHECK_CALL_ABORT(root["output"].setBinding(outputBuffer));
        pass->dispatchCompute(1, 1, 1);
        pass->end();
        GFX_CHECK_CALL_ABORT(queue->submit(commands->finish()));
        GFX_CHECK_CALL_ABORT(queue->waitOnHost());

        CooperativeVectorMatrixDesc linearDesc = scratchDesc;
        linearDesc.layout = CooperativeVectorMatrixLayout::RowMajor;
        linearDesc.size = kCoopVecWeightCount * sizeof(uint16_t);
        linearDesc.rowColumnStride = kCoopVecInputSize * sizeof(uint16_t);
        commands = queue->createCommandEncoder();
        commands->convertCooperativeVectorMatrix(
            gradientBuffer,
            &linearDesc,
            firstScratch,
            &scratchDesc,
            1);
        linearDesc.offset = kCoopVecSecondLayerOffset * sizeof(uint16_t);
        commands->convertCooperativeVectorMatrix(
            gradientBuffer,
            &linearDesc,
            secondScratch,
            &scratchDesc,
            1);
        GFX_CHECK_CALL_ABORT(queue->submit(commands->finish()));
        GFX_CHECK_CALL_ABORT(queue->waitOnHost());

        auto coopOutputs = readBackVector<float>(device, outputBuffer, kCoopVecTotalOutputCount);
        auto coopGradHalf = readBackVector<uint16_t>(device, gradientBuffer, kCoopVecParamCount);
        std::vector<float> coopGradFloat(kCoopVecParamCount);
        for (size_t i = 0; i < kCoopVecParamCount; ++i)
        {
            coopGradFloat[i] = Slang::HalfToFloat(coopGradHalf[i]);
        }

        checkFloatArraysClose(coopOutputs, reference.outputs, 1e-3f);
        checkFloatArraysClose(coopGradFloat, reference.gradients, 1e-3f);
    }

    // -------------------------------------------------------------------------
    // Case 2: Multi-thread FP16 compute + FP32 gradient accumulation compared
    //         directly against InlineVector<float>. Uses a high-dynamic-range
    //         batch (16.0 + 1/128) where FP16 accumulation would lose the small
    //         contribution (ulp(16.0) in FP16 is 1/64), while FP32 preserves it.
    // -------------------------------------------------------------------------
    {
        std::array<float, kCoopVecBatchSize * 2 * kCoopVecInputSize> batchInputs = {};
        std::array<float, kCoopVecBatchSize * 2 * kCoopVecOutputSize> batchDy = {};
        for (int b = 0; b < kCoopVecBatchSize; ++b)
        {
            for (int layer = 0; layer < 2; ++layer)
            {
                int inBase = (b * 2 + layer) * kCoopVecInputSize;
                int dyBase = (b * 2 + layer) * kCoopVecOutputSize;
                for (int col = 0; col < kCoopVecInputSize; ++col)
                {
                    if (b == 0)
                        batchInputs[inBase + col] = 16.0f;
                    else if (b == 1)
                        batchInputs[inBase + col] = 0.0625f; // 1/16
                    else
                        batchInputs[inBase + col] = float((col + b) % 3) * 0.25f;
                }
                for (int row = 0; row < kCoopVecOutputSize; ++row)
                {
                    if (b == 0)
                        batchDy[dyBase + row] = (row % 2 == 0) ? 1.0f : 16.0f;
                    else if (b == 1)
                        batchDy[dyBase + row] =
                            (row % 2 == 0) ? 0.125f : 0.0078125f; // 1/8 or 1/128
                    else
                        batchDy[dyBase + row] = float((row + b) % 2) * 0.0625f;
                }
            }
        }

        auto batchInputBuffer =
            createCoopVecBuffer(device, sizeof(batchInputs), batchInputs.data());
        auto batchDyBuffer = createCoopVecBuffer(device, sizeof(batchDy), batchDy.data());

        auto reference = runInlineVectorReference(
            device,
            refPipeline,
            paramsFloat,
            batchInputBuffer,
            batchDyBuffer);

        constexpr auto fp32 = CooperativeVectorComponentType::Float32;
        constexpr auto trainingOptimal = CooperativeVectorMatrixLayout::TrainingOptimal;
        CooperativeVectorMatrixDesc scratchDesc = {};
        scratchDesc.rowCount = kCoopVecOutputSize;
        scratchDesc.colCount = kCoopVecInputSize;
        scratchDesc.componentType = fp32;
        scratchDesc.layout = trainingOptimal;
        GFX_CHECK_CALL_ABORT(device->getCooperativeVectorMatrixSize(
            kCoopVecOutputSize,
            kCoopVecInputSize,
            fp32,
            trainingOptimal,
            0,
            &scratchDesc.size));

        const std::array<float, kCoopVecParamCount> zeroGradients = {};
        const std::vector<uint8_t> zeroScratch(scratchDesc.size);
        auto gradientBuffer =
            createCoopVecBuffer(device, sizeof(zeroGradients), zeroGradients.data());
        auto firstScratch = createCoopVecBuffer(device, zeroScratch.size(), zeroScratch.data());
        auto secondScratch = createCoopVecBuffer(device, zeroScratch.size(), zeroScratch.data());
        auto outputBuffer =
            createCoopVecBuffer(device, kCoopVecTotalOutputCount * sizeof(float), nullptr);

        auto commands = queue->createCommandEncoder();
        auto pass = commands->beginComputePass();
        ShaderCursor root(pass->bindPipeline(fp32Pipeline));
        GFX_CHECK_CALL_ABORT(root["parameters"].setData(parameterBuffer->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["gradientsFP32"].setData(gradientBuffer->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["firstWeightGradient"].setData(firstScratch->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(
            root["secondWeightGradient"].setData(secondScratch->getDeviceAddress()));
        GFX_CHECK_CALL_ABORT(root["batchInputs"].setBinding(batchInputBuffer));
        GFX_CHECK_CALL_ABORT(root["batchOutputGradients"].setBinding(batchDyBuffer));
        GFX_CHECK_CALL_ABORT(root["output"].setBinding(outputBuffer));
        pass->dispatchCompute(1, 1, 1);
        pass->end();
        GFX_CHECK_CALL_ABORT(queue->submit(commands->finish()));
        GFX_CHECK_CALL_ABORT(queue->waitOnHost());

        CooperativeVectorMatrixDesc linearDesc = scratchDesc;
        linearDesc.layout = CooperativeVectorMatrixLayout::RowMajor;
        linearDesc.size = kCoopVecWeightCount * sizeof(float);
        linearDesc.rowColumnStride = kCoopVecInputSize * sizeof(float);
        commands = queue->createCommandEncoder();
        commands->convertCooperativeVectorMatrix(
            gradientBuffer,
            &linearDesc,
            firstScratch,
            &scratchDesc,
            1);
        linearDesc.offset = kCoopVecSecondLayerOffset * sizeof(float);
        commands->convertCooperativeVectorMatrix(
            gradientBuffer,
            &linearDesc,
            secondScratch,
            &scratchDesc,
            1);
        GFX_CHECK_CALL_ABORT(queue->submit(commands->finish()));
        GFX_CHECK_CALL_ABORT(queue->waitOnHost());

        auto coopOutputs = readBackVector<float>(device, outputBuffer, kCoopVecTotalOutputCount);
        auto coopGradFloat = readBackVector<float>(device, gradientBuffer, kCoopVecParamCount);

        // Verify exact match with InlineVector<float> (including 16.0 + 1/128 terms).
        checkFloatArraysClose(coopOutputs, reference.outputs, 1e-3f);
        checkFloatArraysClose(coopGradFloat, reference.gradients, 1e-5f);

        // Explicitly confirm FP32 precision was retained for both weight and bias gradients
        // where FP16 accumulation (ulp(16.0) = 1/64) cannot represent odd multiples of 1/128.
        SLANG_CHECK(std::fabs(coopGradFloat[0] - 16.0078125f) < 1e-5f);
        SLANG_CHECK(std::fabs(coopGradFloat[kCoopVecWeightCount + 1] - 16.0703125f) < 1e-5f);
    }
}
} // namespace gfx_test
