// Execute either compiler's exact output with identical bindings and GPU timing boundaries.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <slang-rhi.h>
#include <slang-rhi/shader-cursor.h>
#include <string>
#include <vector>
using namespace rhi;
#include "binary-cache.h"

static bool check(Result result, const char* operation)
{
    if (SLANG_SUCCEEDED(result))
        return true;
    fprintf(stderr, "%s failed: %x\n", operation, unsigned(result));
    return false;
}
#define CHECK(call)            \
    if (!check((call), #call)) \
    return false

static std::string quote(const char* value)
{
    std::string result = "\"";
    for (const unsigned char* p = (const unsigned char*)(value ? value : ""); *p; ++p)
    {
        if (*p == '"' || *p == '\\')
            result += '\\';
        if (*p < 32)
        {
            char escaped[7];
            snprintf(escaped, sizeof(escaped), "\\u%04x", *p);
            result += escaped;
        }
        else
            result += char(*p);
    }
    return result + '"';
}

static float inputValue(uint32_t i)
{
    return 0.1f + float(i % 251) * 0.002f;
}

struct Benchmark
{
    ReferenceCode binary;
    ComPtr<IDevice> device;
    ComPtr<slang::ISession> session;
    ComPtr<ICommandQueue> queue;
    ComPtr<IComputePipeline> pipeline;
    ComPtr<IBuffer> input, output;
    ComPtr<IQueryPool> queries;
    uint32_t count, batch;
    std::string caseName;

    bool initialize(const char* backend, const char* directory, const char* code)
    {
        DeviceDesc desc = {};
        desc.deviceType = std::string(backend) == "cuda" ? DeviceType::CUDA : DeviceType::D3D12;
        desc.persistentShaderCache = &binary;
        desc.slang.searchPaths = &directory;
        desc.slang.searchPathCount = 1;
        desc.slang.targetProfile = "sm_6_6";
        desc.slang.optimizationLevel = SLANG_OPTIMIZATION_LEVEL_MAXIMAL;
        CHECK(getRHI()->createDevice(desc, device.writeRef()));
        if (!device->hasFeature(Feature::TimestampQuery) || !device->getInfo().timestampFrequency)
            return false;
        queue = device->getQueue(QueueType::Graphics);
        CHECK(device->getSlangSession(session.writeRef()));
        ComPtr<slang::IBlob> diagnostics;
        auto module = session->loadModule("main", diagnostics.writeRef());
        if (!module)
            return false;
        ComPtr<slang::IEntryPoint> entry;
        CHECK(module->findEntryPointByName("computeMain", entry.writeRef()));
        slang::IComponentType* parts[] = {module, entry};
        ComPtr<slang::IComponentType> composite, linked;
        CHECK(session->createCompositeComponentType(
            parts,
            2,
            composite.writeRef(),
            diagnostics.writeRef()));
        CHECK(composite->link(linked.writeRef(), diagnostics.writeRef()));
        linked->getEntryPointHash(0, 0, binary.key.writeRef());
        if (!binary.load(code))
            return false;
        ShaderProgramDesc programDesc = {};
        programDesc.slangGlobalScope = linked;
        ComPtr<IShaderProgram> program;
        CHECK(device->createShaderProgram(programDesc, program.writeRef(), diagnostics.writeRef()));
        ComputePipelineDesc pipelineDesc = {};
        pipelineDesc.program = program;
        pipelineDesc.compilationPolicy = PipelineCompilationPolicy::Immediate;
        CHECK(device->createComputePipeline(pipelineDesc, pipeline.writeRef()));
        if (!binary.hits || binary.misses)
            return false;
        std::vector<float> values(count);
        for (uint32_t i = 0; i < count; ++i)
            values[i] = inputValue(i);
        BufferDesc buffer = {};
        buffer.size = uint64_t(count) * sizeof(float);
        buffer.elementSize = sizeof(float);
        buffer.usage = BufferUsage::ShaderResource | BufferUsage::UnorderedAccess |
                       BufferUsage::CopySource | BufferUsage::CopyDestination;
        buffer.memoryType = MemoryType::DeviceLocal;
        CHECK(device->createBuffer(buffer, values.data(), input.writeRef()));
        std::fill(values.begin(), values.end(), -999.0f);
        CHECK(device->createBuffer(buffer, values.data(), output.writeRef()));
        QueryPoolDesc query = {};
        query.type = QueryType::Timestamp;
        query.count = 2;
        CHECK(device->createQueryPool(query, queries.writeRef()));
        return true;
    }

    bool sample(double& ms)
    {
        CHECK(queries->reset());
        auto encoder = queue->createCommandEncoder();
        if (!encoder)
            return false;
        encoder->setBufferState(input, ResourceState::ShaderResource);
        encoder->setBufferState(output, ResourceState::UnorderedAccess);
        encoder->globalBarrier();
        encoder->writeTimestamp(queries, 0);
        for (uint32_t iteration = 0; iteration < batch; ++iteration)
        {
            encoder->globalBarrier();
            auto pass = encoder->beginComputePass();
            auto root = pass->bindPipeline(pipeline);
            if (!root)
                return false;
            ShaderCursor cursor(root);
            CHECK(cursor["inputData"].setBinding(input));
            CHECK(cursor["outputData"].setBinding(output));
            CHECK(cursor["Params"]["count"].setData(count));
            uint32_t width = 256 * 64;
            CHECK(cursor["Params"]["dispatchWidth"].setData(width));
            pass->dispatchCompute(256, (count + width - 1) / width, 1);
            pass->end();
        }
        encoder->globalBarrier();
        encoder->writeTimestamp(queries, 1);
        auto commands = encoder->finish();
        if (!commands)
            return false;
        CHECK(queue->submit(commands));
        CHECK(queue->waitOnHost());
        uint64_t ticks[2];
        CHECK(queries->getResult(0, 2, ticks));
        if (ticks[1] <= ticks[0])
            return false;
        ms = double(ticks[1] - ticks[0]) * 1000.0 / double(device->getInfo().timestampFrequency) /
             batch;
        return true;
    }

    // Independent CPU expectations check every output, including unwritten/NaN values.
    bool validate()
    {
        std::vector<float> actual(count);
        CHECK(device->readBuffer(output, 0, uint64_t(count) * sizeof(float), actual.data()));
        uint32_t size = uint32_t(std::stoul(caseName.substr(caseName.rfind('_') + 1)));
        for (uint32_t i = 0; i < count; ++i)
        {
            float x = inputValue(i);
            if (caseName.find("registers_") == 0)
            {
                float values[48];
                for (uint32_t j = 0; j < size; ++j)
                    values[j] = inputValue((i + j * 17) % count) + float(j) * 0.001f;
                x = 0;
                for (uint32_t k = 0; k < size * 2; ++k)
                {
                    uint32_t a = (i + k * 7) % size, b = (a + 3) % size;
                    values[a] = values[a] * 0.91f + values[b] * 0.07f;
                    x += values[a];
                }
                x /= float(size * 2);
            }
            else if (caseName.find("loops_") == 0)
            {
                for (uint32_t j = 0; j < size; ++j)
                    for (uint32_t k = 0; k < 4 + i % 5; ++k)
                        x = x * 0.97f + inputValue((i + j * 13 + k * 7) % count) * 0.02f +
                            float(k) * 0.0001f;
            }
            else
                for (uint32_t j = 0; j < size; ++j)
                {
                    float y = inputValue((i + j * 17) % count);
                    x = ((i + j) & 3) == 0 ? x * 0.83f + y * y * 0.13f : x * 0.91f + y * 0.07f;
                    x = (x * 0.98f + 0.001f) * 0.98f + 0.001f;
                }
            if (!std::isfinite(actual[i]) || std::abs(actual[i] - x) > 2e-4f * (1 + std::abs(x)))
            {
                fprintf(
                    stderr,
                    "Validation failed at %u: got %.9g expected %.9g\n",
                    i,
                    actual[i],
                    x);
                return false;
            }
        }
        return true;
    }
};

int main(int argc, char** argv)
{
    if (argc != 8)
    {
        fprintf(stderr, "backend case source-directory binary elements batch samples\n");
        return 1;
    }
    Benchmark bench;
    bench.caseName = argv[2];
    const std::vector<std::string> cases =
        {"registers_16", "registers_48", "loops_8", "loops_32", "material_8", "material_32"};
    if (std::find(cases.begin(), cases.end(), bench.caseName) == cases.end() ||
        (std::string(argv[1]) != "cuda" && std::string(argv[1]) != "d3d12"))
        return 1;
    bench.count = uint32_t(atoi(argv[5]));
    bench.batch = uint32_t(atoi(argv[6]));
    uint32_t samples = uint32_t(atoi(argv[7]));
    if (bench.count < 65536 || bench.count > 16777216 || bench.count % 256 || !bench.batch ||
        bench.batch > 2048 || samples < 3 || samples > 1000)
        return 1;
    if (!bench.initialize(argv[1], argv[3], argv[4]))
        return 1;
    double ms;
    for (int i = 0; i < 3; ++i)
        if (!bench.sample(ms))
            return 1;
    if (!bench.validate())
        return 1;
    // CPU validation leaves the GPU idle. Recondition it for a fixed GPU-time budget
    // before sampling; do not select samples or stop warming up based on stability.
    double conditioningGpuMs = 0;
    uint32_t conditioningBatches = 0;
    auto conditioningStart = std::chrono::steady_clock::now();
    while (conditioningGpuMs < 1000.0 && conditioningBatches < 10000)
    {
        ++conditioningBatches;
        if (!bench.sample(ms))
            return 1;
        conditioningGpuMs += ms * bench.batch;
    }
    double conditioningWallMs = std::chrono::duration<double, std::milli>(
                                    std::chrono::steady_clock::now() - conditioningStart)
                                    .count();
    // A capped warmup is an unqualified runtime observation, not lost compile data.
    // Emit provenance and an empty sample array so the collector can retain the failure.
    std::vector<double> timings(conditioningGpuMs >= 1000.0 ? samples : 0);
    for (auto& value : timings)
        if (!bench.sample(value))
            return 1;
    if (!bench.validate())
        return 1;
    printf(
        "{\"runtime_policy\":\"gpu-conditioning-1000ms-after-validation-v1\",\"conditioning_gpu_"
        "ms\":%.9g,\"conditioning_wall_ms\":%.9g,\"conditioning_batches\":%u,",
        conditioningGpuMs,
        conditioningWallMs,
        conditioningBatches);
    printf(
        "\"validated\":true,\"compiler\":\"%s\",\"rhi\":\"%s\",\"gpu_ms\":[",
        bench.session->getGlobalSession()->getBuildTagString(),
        COMPARISON_RHI_REV);
    for (size_t i = 0; i < timings.size(); ++i)
        printf("%s%.9g", i ? "," : "", timings[i]);
    printf(
        "],\"adapter\":%s,\"timestamp_frequency\":%llu}\n",
        quote(bench.device->getInfo().adapterName).c_str(),
        (unsigned long long)bench.device->getInfo().timestampFrequency);
    return 0;
}
