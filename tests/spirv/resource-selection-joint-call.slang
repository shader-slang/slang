//TEST:SIMPLE(filecheck=CALL): -target spirv-asm -stage fragment -entry assignedTogether -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=COUNT): -target spirv-asm -stage fragment -entry assignedTogether -O0
//TEST:SIMPLE(filecheck=CALL-GLSL): -target glsl -stage fragment -entry assignedTogether -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=DIRECT): -target spirv-asm -stage fragment -entry sampledDirectly -O0 -validate-ir -validate-ir-detailed

// Resources that are chosen together need one branch, not one branch per resource.

Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
cbuffer Settings
{
    uint useMossOnTop;
};

struct Swatches
{
    Texture2D<float4> upper;
    SamplerState upperSampler;
    Texture2D<float4> lower;
    SamplerState lowerSampler;
};

float4 blendSwatches(Swatches swatches, float2 uv)
{
    float4 upper = swatches.upper.SampleLevel(swatches.upperSampler, uv, 0);
    float4 lower = swatches.lower.SampleLevel(swatches.lowerSampler, uv * 2, 0);
    return upper + lower;
}

// `assignedTogether` assigns two textures and two samplers in both branches of one `if` and
// passes them to one call. Only two of the sixteen combinations of those four resources can
// occur. We require the shape of a call written once per branch: one conditional branch around
// two calls. The checks follow the condition of the `if` to each arm, to the samplers that arm
// passes, and into the specialization it calls, which pairs them with its two textures. They
// cover the complete module at `-O0`, where the callees contain neither calls nor branches.
// COUNT: %assignedTogether = OpFunction
// COUNT-NOT: OpFunctionEnd
// COUNT: OpFunctionCall
// COUNT-NOT: OpFunctionEnd
// COUNT: OpFunctionCall
// COUNT-NOT: OpFunctionCall
// COUNT: OpFunctionEnd
// CALL: %assignedTogether = OpFunction
// CALL: %[[MOSS_ON_TOP:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// CALL: %[[SAND_ON_TOP:[^ ]+]] = OpLogicalNot %bool %[[MOSS_ON_TOP]]{{( |$)}}
// CALL-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CALL: OpBranchConditional %[[SAND_ON_TOP]] %[[SAND_ARM:[^ ]+]] %[[MOSS_ARM:[^ ]+]]{{( |$)}}
// CALL: %[[SAND_ARM]] = OpLabel
// CALL-DAG: %[[LOWER_OF_SAND:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// CALL-DAG: %[[UPPER_OF_SAND:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// CALL: OpFunctionCall %v4float %[[SAND_CALLEE:[^ ]+]] %[[UPPER_OF_SAND]] %[[LOWER_OF_SAND]]{{( |$)}}
// CALL-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CALL: %[[MOSS_ARM]] = OpLabel
// CALL-DAG: %[[UPPER_OF_MOSS:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// CALL-DAG: %[[LOWER_OF_MOSS:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// CALL: OpFunctionCall %v4float %[[MOSS_CALLEE:[^ ]+]] %[[UPPER_OF_MOSS]] %[[LOWER_OF_MOSS]]{{( |$)}}
// CALL-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CALL: %[[SAND_CALLEE]] = OpFunction
// CALL: %[[SAND_UPPER_SAMPLER:[^ ]+]] = OpFunctionParameter
// CALL: %[[SAND_LOWER_SAMPLER:[^ ]+]] = OpFunctionParameter
// CALL: %[[SAND_UPPER:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// CALL: OpSampledImage {{[^ ]+}} %[[SAND_UPPER]] %[[SAND_UPPER_SAMPLER]]{{( |$)}}
// CALL: %[[SAND_LOWER:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// CALL: OpSampledImage {{[^ ]+}} %[[SAND_LOWER]] %[[SAND_LOWER_SAMPLER]]{{( |$)}}
// CALL-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CALL: %[[MOSS_CALLEE]] = OpFunction
// CALL: %[[MOSS_UPPER_SAMPLER:[^ ]+]] = OpFunctionParameter
// CALL: %[[MOSS_LOWER_SAMPLER:[^ ]+]] = OpFunctionParameter
// CALL: %[[MOSS_UPPER:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// CALL: OpSampledImage {{[^ ]+}} %[[MOSS_UPPER]] %[[MOSS_UPPER_SAMPLER]]{{( |$)}}
// CALL: %[[MOSS_LOWER:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// CALL: OpSampledImage {{[^ ]+}} %[[MOSS_LOWER]] %[[MOSS_LOWER_SAMPLER]]{{( |$)}}
// CALL-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CALL-GLSL-NOT: {{if\(|switch\(}}
// CALL-GLSL: if(
// CALL-GLSL-NOT: {{if\(|switch\(}}
float4 assignedTogether(float2 uv : TEXCOORD) : SV_Target
{
    Swatches swatches;
    if (useMossOnTop != 0)
    {
        swatches.upper = mossColor;
        swatches.upperSampler = mossSampler;
        swatches.lower = sandColor;
        swatches.lowerSampler = sandSampler;
    }
    else
    {
        swatches.upper = sandColor;
        swatches.upperSampler = sandSampler;
        swatches.lower = mossColor;
        swatches.lowerSampler = mossSampler;
    }
    return blendSwatches(swatches, uv);
}

// `sampledDirectly` samples a texture with a sampler that one `if` assigned. The sample reaches
// resource selection as a combined texture-sampler constructed from the two parameters of the
// block after the `if`. That constructor has the two alternatives of the `if`, not one per
// combination of a texture and a sampler, so the sample has two copies under one branch.
// DIRECT: %sampledDirectly = OpFunction
// DIRECT: %[[USE_MOSS:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// DIRECT: %[[USE_SAND:[^ ]+]] = OpLogicalNot %bool %[[USE_MOSS]]{{( |$)}}
// DIRECT: %[[MOSS_PAIR_CHOSEN:[^ ]+]] = OpLogicalNot %bool %[[USE_SAND]]{{( |$)}}
// DIRECT-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// DIRECT: OpBranchConditional %[[MOSS_PAIR_CHOSEN]] %[[MOSS_ARM:[^ ]+]] %[[SAND_ARM:[^ ]+]]{{( |$)}}
// DIRECT: %[[MOSS_ARM]] = OpLabel
// DIRECT: %[[MOSS_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// DIRECT: %[[MOSS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// DIRECT: %[[MOSS_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[MOSS_TEXTURE]] %[[MOSS_SAMPLER]]{{( |$)}}
// DIRECT: OpImageSampleExplicitLod {{[^ ]+}} %[[MOSS_PAIR]]{{( |$)}}
// DIRECT-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// DIRECT: %[[SAND_ARM]] = OpLabel
// DIRECT: %[[SAND_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// DIRECT: %[[SAND_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// DIRECT: %[[SAND_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[SAND_TEXTURE]] %[[SAND_SAMPLER]]{{( |$)}}
// DIRECT: OpImageSampleExplicitLod {{[^ ]+}} %[[SAND_PAIR]]{{( |$)}}
// DIRECT-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
float4 sampledDirectly(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (useMossOnTop != 0)
    {
        color = mossColor;
        sampler = mossSampler;
    }
    else
    {
        color = sandColor;
        sampler = sandSampler;
    }
    return color.SampleLevel(sampler, uv, 0);
}
