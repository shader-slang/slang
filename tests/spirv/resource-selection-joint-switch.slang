//TEST:SIMPLE(filecheck=SIX): -target spirv-asm -stage fragment -entry sixCombinations -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=SEVEN): -target spirv-asm -stage fragment -entry sevenCombinations -O0 -validate-ir -validate-ir-detailed

// Each switch case supplies a complete tuple of resources to the call. Although each of the
// three arguments has two possible values, neither switch supplies all eight combinations.
Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
cbuffer Settings
{
    uint variant;
};

float4 sampleBlend(
    Texture2D<float4> color,
    SamplerState sampler,
    Texture2D<float4> glaze,
    float2 uv)
{
    return color.SampleLevel(sampler, uv, 0) + glaze.SampleLevel(sampler, uv, 1);
}

// Follow all six cases to the sampler passed at each call site and the two textures used in
// its specialization.
// SIX: OpSwitch {{[^ ]+}} %[[CASE_REST:[^ ]+]] 0 %[[CASE_0:[^ ]+]] 1 %[[CASE_1:[^ ]+]] 2 %[[CASE_2:[^ ]+]] 3 %[[CASE_3:[^ ]+]] 4 %[[CASE_4:[^ ]+]]{{$}}
// SIX: %[[FINAL:[^ ]+]] = OpPhi %uint %uint_5 %[[CASE_0]] %uint_4 %[[CASE_1]] %uint_3 %[[CASE_2]] %uint_2 %[[CASE_3]] %uint_1 %[[CASE_4]] %uint_0 %[[CASE_REST]]{{$}}
// SIX-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// SIX: OpSwitch %[[FINAL]] %[[IS_5:[^ ]+]] 0 %[[IS_0:[^ ]+]] 1 %[[IS_1:[^ ]+]] 2 %[[IS_2:[^ ]+]] 3 %[[IS_3:[^ ]+]] 4 %[[IS_4:[^ ]+]]{{$}}
// SIX: %[[IS_5]] = OpLabel
// SIX: %[[IS_5_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[MM_CALLEE:[^ ]+]] %[[IS_5_SAMPLER]]{{( |$)}}
// SIX: %[[IS_0]] = OpLabel
// SIX: %[[IS_0_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[SS_CALLEE:[^ ]+]] %[[IS_0_SAMPLER]]{{( |$)}}
// SIX: %[[IS_1]] = OpLabel
// SIX: %[[IS_1_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[SM_CALLEE:[^ ]+]] %[[IS_1_SAMPLER]]{{( |$)}}
// SIX: %[[IS_2]] = OpLabel
// SIX: %[[IS_2_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[SM_CALLEE]] %[[IS_2_SAMPLER]]{{( |$)}}
// SIX: %[[IS_3]] = OpLabel
// SIX: %[[IS_3_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[MM_CALLEE]] %[[IS_3_SAMPLER]]{{( |$)}}
// SIX: %[[IS_4]] = OpLabel
// SIX: %[[IS_4_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SIX: OpFunctionCall %v4float %[[MS_CALLEE:[^ ]+]] %[[IS_4_SAMPLER]]{{( |$)}}
// SIX-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// SIX: %[[MM_CALLEE]] = OpFunction
// SIX: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SIX: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SIX-NOT: OpLoad {{[^ ]+}} %{{(moss|sand)}}Color{{( |$)}}
// SIX: %[[SS_CALLEE]] = OpFunction
// SIX: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SIX: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SIX-NOT: OpLoad {{[^ ]+}} %{{(moss|sand)}}Color{{( |$)}}
// SIX: %[[SM_CALLEE]] = OpFunction
// SIX: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SIX: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SIX-NOT: OpLoad {{[^ ]+}} %{{(moss|sand)}}Color{{( |$)}}
// SIX: %[[MS_CALLEE]] = OpFunction
// SIX: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SIX: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SIX-NOT: OpLoad {{[^ ]+}} %{{(moss|sand)}}Color{{( |$)}}
float4 sixCombinations(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    Texture2D<float4> glaze;
    switch (variant)
    {
    case 0: color = mossColor; sampler = mossSampler; glaze = mossColor; break;
    case 1: color = mossColor; sampler = mossSampler; glaze = sandColor; break;
    case 2: color = mossColor; sampler = sandSampler; glaze = mossColor; break;
    case 3: color = sandColor; sampler = mossSampler; glaze = mossColor; break;
    case 4: color = sandColor; sampler = sandSampler; glaze = mossColor; break;
    default: color = sandColor; sampler = sandSampler; glaze = sandColor; break;
    }
    return sampleBlend(color, sampler, glaze, uv);
}

// Adding a seventh distinct tuple adds exactly one call. All seven are selected together,
// even though each of the three resource parameters has just two possible values.
// SEVEN: %sevenCombinations = OpFunction
// SEVEN: OpSwitch
// SEVEN: %[[TUPLE:[^ ]+]] = OpPhi %uint
// SEVEN: OpSwitch %[[TUPLE]]
// SEVEN-COUNT-7: OpFunctionCall
// SEVEN-NOT: OpFunctionCall
// SEVEN: OpFunctionEnd
float4 sevenCombinations(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    Texture2D<float4> glaze;
    switch (variant)
    {
    case 0: color = mossColor; sampler = mossSampler; glaze = mossColor; break;
    case 1: color = mossColor; sampler = mossSampler; glaze = sandColor; break;
    case 2: color = mossColor; sampler = sandSampler; glaze = mossColor; break;
    case 3: color = sandColor; sampler = mossSampler; glaze = mossColor; break;
    case 4: color = sandColor; sampler = sandSampler; glaze = mossColor; break;
    case 5: color = mossColor; sampler = sandSampler; glaze = sandColor; break;
    default: color = sandColor; sampler = sandSampler; glaze = sandColor; break;
    }
    return sampleBlend(color, sampler, glaze, uv);
}
