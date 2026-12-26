//TEST:SIMPLE(filecheck=PROJECTED): -target spirv-asm -stage fragment -entry threeProjected -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=PROJECTED): -target spirv-asm -stage fragment -entry threeProjected -validate-ir -validate-ir-detailed -O1
//TEST:SIMPLE(filecheck=TWICE): -target spirv-asm -stage fragment -entry usedTwice -O0 -validate-ir -validate-ir-detailed

// A select or constructor that is not decided together with another value has a choice of its
// own.

Texture2D<float4> canvases[8];
Texture2D<float4> plainA;
Texture2D<float4> plainB;
SamplerState dullSampler;
SamplerState crispSampler;
SamplerState softSampler;
uniform uint slotA;
uniform uint slotB;
uniform uint slotC;

// The three pairs project to one texture-array recipe with three index payloads. Each later
// payload is merged under one comparison of the pair's selector with that pair's number, so the
// fetch needs nine selects: five for the three index payloads and four for the two merges. The
// output is the same with and without shared choices; a merge that tests more than its own
// number adds selects.
// PROJECTED: %threeProjected = OpFunction
// PROJECTED-COUNT-9: OpSelect
// PROJECTED-NOT: OpSelect
// PROJECTED: OpAccessChain {{[^ ]+}} %canvases
// PROJECTED: OpImageFetch
// PROJECTED-NOT: OpImageFetch
float4 threeProjected(float2 uv : TEXCOORD) : SV_Target
{
    Sampler2D<float4> picked = select(uv.x > 0.5,
        __makeCombinedTextureSampler(canvases[slotA], dullSampler),
        select(uv.y > 0.5,
            __makeCombinedTextureSampler(canvases[slotB], crispSampler),
            __makeCombinedTextureSampler(canvases[slotC], softSampler)));
    return picked.Load(int3(0));
}

float4 loadBoth(Texture2D<float4> first, Texture2D<float4> second)
{
    return first.Load(int3(0)) + second.Load(int3(1, 1, 0));
}

// Both arguments use the same chosen texture. Follow each arm of the condition into its
// specialization to check that both loads read the texture selected by that arm.
// TWICE: %usedTwice = OpFunction
// TWICE: %[[USE_A:[^ ]+]] = OpFOrdGreaterThan %bool {{[^ ]+}} %float_0_5{{( |$)}}
// TWICE-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// TWICE: OpBranchConditional %[[USE_A]] %[[A_ARM:[^ ]+]] %[[B_ARM:[^ ]+]]{{( |$)}}
// TWICE: %[[A_ARM]] = OpLabel
// TWICE: OpFunctionCall %v4float %[[A_CALLEE:[^ ]+]]{{( |$)}}
// TWICE-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// TWICE: %[[B_ARM]] = OpLabel
// TWICE: OpFunctionCall %v4float %[[B_CALLEE:[^ ]+]]{{( |$)}}
// TWICE-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// TWICE: %[[A_CALLEE]] = OpFunction
// TWICE-NOT: OpLoad {{[^ ]+}} %plainB{{( |$)}}
// TWICE: OpLoad {{[^ ]+}} %plainA{{( |$)}}
// TWICE: OpLoad {{[^ ]+}} %plainA{{( |$)}}
// TWICE: %[[B_CALLEE]] = OpFunction
// TWICE-NOT: OpLoad {{[^ ]+}} %plainA{{( |$)}}
// TWICE: OpLoad {{[^ ]+}} %plainB{{( |$)}}
// TWICE: OpLoad {{[^ ]+}} %plainB{{( |$)}}
float4 usedTwice(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> t = select(uv.x > 0.5, plainA, plainB);
    return loadBoth(t, t);
}
