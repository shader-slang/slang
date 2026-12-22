//TEST:SIMPLE(filecheck=KEPT): -target spirv-asm -stage fragment -entry keptOrReplaced -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=LOCAL): -target spirv-asm -stage fragment -entry chosenInLoop -O0 -validate-ir -validate-ir-detailed
Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
cbuffer Settings
{
    uint count;
};

// Each iteration can keep the texture and sampler selected by the preceding iteration. Both
// values have a cyclic dependency, so each has its own selector on the loop back edge.
// KEPT: %keptOrReplaced = OpFunction
// KEPT: %color = OpPhi %bool %[[NEXT_COLOR:[^ ]+]] %[[BACK:[^ ]+]] %true %[[ENTRY:[^ ]+]]{{$}}
// KEPT: %sampler = OpPhi %bool %[[NEXT_SAMPLER:[^ ]+]] %[[BACK]] %true %[[ENTRY]]{{$}}
// KEPT: OpLoopMerge {{[^ ]+}} %[[BACK]] None
// KEPT: %[[NEXT_COLOR]] = OpPhi %bool %false %[[REPLACE:[^ ]+]] %color %[[KEEP:[^ ]+]]{{$}}
// KEPT: %[[NEXT_SAMPLER]] = OpPhi %bool %false %[[REPLACE]] %sampler %[[KEEP]]{{$}}
float4 keptOrReplaced(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color = mossColor;
    SamplerState sampler = mossSampler;
    for (uint i = 0; i < count; i++)
    {
        if (uv.x > float(i))
        {
            color = sandColor;
            sampler = sandSampler;
        }
    }
    return color.SampleLevel(sampler, uv, 0);
}

// Each iteration also permits an acyclic choice. Both resources come from this iteration's
// branch and are consumed before the next iteration. Only the sampled result crosses the back
// edge, so the loop body needs two samples, one for each reachable pair.
// LOCAL: %chosenInLoop = OpFunction
// LOCAL: OpLoopMerge
// LOCAL-COUNT-2: OpImageSampleExplicitLod
// LOCAL-NOT: OpImageSampleExplicitLod
// LOCAL: OpFunctionEnd
float4 chosenInLoop(float2 uv : TEXCOORD) : SV_Target
{
    float4 sum = 0;
    for (uint i = 0; i < count; i++)
    {
        Texture2D<float4> color;
        SamplerState sampler;
        if (uv.x > float(i))
        {
            color = mossColor;
            sampler = mossSampler;
        }
        else
        {
            color = sandColor;
            sampler = sandSampler;
        }
        sum += color.SampleLevel(sampler, uv, 0);
    }
    return sum;
}
