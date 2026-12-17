//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK): -output-using-type -Xslang -O0
//TEST:COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK): -output-using-type -Xslang -O1
//TEST:SIMPLE(filecheck=CALLS): -target spirv-asm -stage compute -entry computeMain -O0 -validate-ir -validate-ir-detailed

// Each invocation chooses a texture together with a sampler in several ways and compares every
// sample with one computed from ordinary values, without selecting any resource. We use gradient
// textures of different sizes with point and linear filtering, sampled away from texel centers,
// so that all four texture/sampler pairs give different colors; the last output checks that the
// fixture distinguishes them on the test device. An invocation passes seven comparisons:
//
// - A pair assigned in the two branches of one `if`.
// - That pair together with a sampler selected on a different condition.
// - A pair replaced or kept on every iteration of a loop.
// - A pair assigned in a `switch` with three cases, used together, by its texture alone and by
//   its sampler alone.
// - A combined texture-sampler built from that pair.
//
// At `-O0` the helpers remain calls, so their number is the number of copies: two for the `if`,
// two by two with the independent sampler, four for the loop-carried pair and three for the `switch`.
// CALLS: %computeMain = OpFunction
// CALLS-COUNT-2: OpFunctionCall %v4float %samplePair{{(_[0-9]+)? }}
// CALLS-NOT: OpFunctionCall %v4float %samplePair{{(_[0-9]+)? }}
// CALLS-COUNT-4: OpFunctionCall %v4float %samplePairAndExtra{{(_[0-9]+)? }}
// CALLS-NOT: OpFunctionCall %v4float %samplePairAndExtra
// CALLS-COUNT-7: OpFunctionCall %v4float %samplePair{{(_[0-9]+)? }}
// CALLS-NOT: OpFunctionCall %v4float %samplePair
// CALLS: OpFunctionEnd

//TEST_INPUT: Texture2D(size=4, content=gradient, format=RGBA8Unorm):name smallTexture
Texture2D<float4> smallTexture;
//TEST_INPUT: Texture2D(size=8, content=gradient, format=RGBA8Unorm):name largeTexture
Texture2D<float4> largeTexture;
//TEST_INPUT: Sampler(filteringMode=point):name pointSampler
SamplerState pointSampler;
//TEST_INPUT: Sampler(filteringMode=linear):name linearSampler
SamplerState linearSampler;
//TEST_INPUT: ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<uint> outputBuffer;

static const float2 kCoordinate = float2(0.4, 0.6);

// The reference result for a pair named by ordinary values: no resource is selected here.
float4 sampleReference(bool useSmall, bool usePoint)
{
    if (useSmall)
    {
        if (usePoint)
            return smallTexture.SampleLevel(pointSampler, kCoordinate, 0);
        return smallTexture.SampleLevel(linearSampler, kCoordinate, 0);
    }
    if (usePoint)
        return largeTexture.SampleLevel(pointSampler, kCoordinate, 0);
    return largeTexture.SampleLevel(linearSampler, kCoordinate, 0);
}

float4 samplePair(Texture2D<float4> texture, SamplerState sampler)
{
    return texture.SampleLevel(sampler, kCoordinate, 0);
}

float4 samplePairAndExtra(Texture2D<float4> texture, SamplerState sampler, SamplerState extra)
{
    return texture.SampleLevel(sampler, kCoordinate, 0) +
           2 * texture.SampleLevel(extra, kCoordinate, 0);
}

[numthreads(8, 1, 1)]
void computeMain(uint3 threadID : SV_DispatchThreadID)
{
    bool first = (threadID.x & 1) != 0;
    bool second = (threadID.x & 2) != 0;
    bool third = (threadID.x & 4) != 0;
    uint passedChecks = 0;

    // The `if` decides the texture and the sampler together.
    Texture2D<float4> texture;
    SamplerState sampler;
    if (first)
    {
        texture = smallTexture;
        sampler = pointSampler;
    }
    else
    {
        texture = largeTexture;
        sampler = linearSampler;
    }
    passedChecks += all(samplePair(texture, sampler) == sampleReference(first, first)) ? 1 : 0;

    // The extra sampler is independent of the pair, so all four combinations occur.
    SamplerState extra = select(second, pointSampler, linearSampler);
    float4 expectedWithExtra =
        sampleReference(first, first) + 2 * sampleReference(first, second);
    passedChecks += all(samplePairAndExtra(texture, sampler, extra) == expectedWithExtra) ? 1 : 0;

    // Each iteration keeps the pair or replaces both of its parts. Invocation 0 keeps the
    // initial pair, invocations 1 and 2 carry a replacement around the back edge, and the others
    // replace a replacement.
    Texture2D<float4> loopTexture = smallTexture;
    SamplerState loopSampler = linearSampler;
    bool loopUsesSmall = true;
    bool loopUsesPoint = false;
    for (uint iteration = 0; iteration < 3; iteration++)
    {
        if (((threadID.x >> iteration) & 1) != 0)
        {
            if (iteration == 1)
            {
                loopTexture = smallTexture;
                loopSampler = pointSampler;
                loopUsesSmall = true;
                loopUsesPoint = true;
            }
            else
            {
                loopTexture = largeTexture;
                loopSampler = pointSampler;
                loopUsesSmall = false;
                loopUsesPoint = true;
            }
        }
    }
    passedChecks +=
        all(samplePair(loopTexture, loopSampler) == sampleReference(loopUsesSmall, loopUsesPoint))
            ? 1
            : 0;

    // Three predecessors give three joint alternatives, two of which share a texture.
    Texture2D<float4> switchTexture;
    SamplerState switchSampler;
    bool switchUsesSmall;
    bool switchUsesPoint;
    switch (threadID.x % 3)
    {
    case 0:
        switchTexture = smallTexture;
        switchSampler = pointSampler;
        switchUsesSmall = true;
        switchUsesPoint = true;
        break;
    case 1:
        switchTexture = smallTexture;
        switchSampler = linearSampler;
        switchUsesSmall = true;
        switchUsesPoint = false;
        break;
    default:
        switchTexture = largeTexture;
        switchSampler = linearSampler;
        switchUsesSmall = false;
        switchUsesPoint = false;
        break;
    }
    passedChecks += all(samplePair(switchTexture, switchSampler) ==
                        sampleReference(switchUsesSmall, switchUsesPoint))
                        ? 1
                        : 0;
    passedChecks += all(switchTexture.SampleLevel(pointSampler, kCoordinate, 0) ==
                        sampleReference(switchUsesSmall, true))
                        ? 1
                        : 0;
    passedChecks += all(largeTexture.SampleLevel(switchSampler, kCoordinate, 0) ==
                        sampleReference(false, switchUsesPoint))
                        ? 1
                        : 0;

    // The combined pair is built from the chosen parts.
    Sampler2D<float4> combined = __makeCombinedTextureSampler(texture, sampler);
    passedChecks +=
        all(combined.SampleLevel(kCoordinate, 0) == sampleReference(first, first)) ? 1 : 0;

    outputBuffer[threadID.x] = passedChecks;

    // Only one invocation writes the fixture check. We compare every pair of direct results so
    // that neither a wrong texture nor a wrong sampler can match the right pair by accident.
    if (threadID.x == 0)
    {
        float4 smallPoint = sampleReference(true, true);
        float4 smallLinear = sampleReference(true, false);
        float4 largePoint = sampleReference(false, true);
        float4 largeLinear = sampleReference(false, false);
        uint distinctPairs = 0;
        distinctPairs += any(smallPoint != smallLinear) ? 1 : 0;
        distinctPairs += any(smallPoint != largePoint) ? 1 : 0;
        distinctPairs += any(smallPoint != largeLinear) ? 1 : 0;
        distinctPairs += any(smallLinear != largePoint) ? 1 : 0;
        distinctPairs += any(smallLinear != largeLinear) ? 1 : 0;
        distinctPairs += any(largePoint != largeLinear) ? 1 : 0;
        outputBuffer[8] = distinctPairs == 6 ? 1 : 0;
    }
}

// CHECK: type: uint32_t
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 1
