//TEST:SIMPLE(filecheck=MIXED): -target spirv-asm -stage fragment -entry mixed -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=NESTED): -target spirv-asm -stage fragment -entry nested -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=CHOSEN): -target spirv-asm -stage fragment -entry chosenOperand -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=SUBSET): -target spirv-asm -stage fragment -entry subset -O0 -validate-ir -validate-ir-detailed

// Arguments that are chosen together share one branch, while an independently chosen argument
// keeps a branch of its own. Each entry point is checked from the decision in the source to the
// resources that every copy uses. The checks cover the complete module at `-O0`; the callees
// contain neither calls nor branches, and each specialization of a callee loads one texture.

Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
cbuffer Settings
{
    uint variant;
};

float4 samplePair(Texture2D<float4> color, SamplerState sampler, float2 uv)
{
    return color.SampleLevel(sampler, uv, 0);
}

float4 sampleTwice(Texture2D<float4> color, SamplerState sampler, SamplerState fine, float2 uv)
{
    return color.SampleLevel(sampler, uv, 0) + color.SampleLevel(fine, uv * 4, 0);
}

// `mixed` passes a texture and a sampler assigned by one `if`, and a second sampler selected on
// a different condition. The call needs two copies for the pair times two for the independent
// sampler: one branch for the pair, and one more in each of its arms.
// MIXED: %[[IS_MOSS:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// MIXED: %[[IS_SAND:[^ ]+]] = OpLogicalNot %bool %[[IS_MOSS]]{{( |$)}}
// MIXED: %[[FINE_IS_MOSS:[^ ]+]] = OpFOrdGreaterThan %bool {{[^ ]+}} %float_0_5{{( |$)}}
// MIXED-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// MIXED: OpBranchConditional %[[IS_SAND]] %[[SAND:[^ ]+]] %[[MOSS:[^ ]+]]{{( |$)}}
// MIXED: %[[SAND]] = OpLabel
// MIXED: OpBranchConditional %[[FINE_IS_MOSS]] %[[SAND_FINE_MOSS:[^ ]+]] %[[SAND_FINE_SAND:[^ ]+]]{{( |$)}}
// MIXED: %[[SAND_FINE_MOSS]] = OpLabel
// MIXED-DAG: %[[SM_FINE:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// MIXED-DAG: %[[SM_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// MIXED: OpFunctionCall %v4float %[[SAND_CALLEE:[^ ]+]] %[[SM_SAMPLER]] %[[SM_FINE]]{{( |$)}}
// MIXED: %[[SAND_FINE_SAND]] = OpLabel
// MIXED: %[[SS_FINE:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// MIXED: %[[SS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// MIXED: OpFunctionCall %v4float %[[SAND_CALLEE]] %[[SS_SAMPLER]] %[[SS_FINE]]{{( |$)}}
// MIXED: %[[MOSS]] = OpLabel
// MIXED: OpBranchConditional %[[FINE_IS_MOSS]] %[[MOSS_FINE_MOSS:[^ ]+]] %[[MOSS_FINE_SAND:[^ ]+]]{{( |$)}}
// MIXED: %[[MOSS_FINE_MOSS]] = OpLabel
// MIXED: %[[MM_FINE:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// MIXED: %[[MM_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// MIXED: OpFunctionCall %v4float %[[MOSS_CALLEE:[^ ]+]] %[[MM_SAMPLER]] %[[MM_FINE]]{{( |$)}}
// MIXED: %[[MOSS_FINE_SAND]] = OpLabel
// MIXED: %[[MS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// MIXED: %[[MS_FINE:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// MIXED: OpFunctionCall %v4float %[[MOSS_CALLEE]] %[[MS_SAMPLER]] %[[MS_FINE]]{{( |$)}}
// MIXED-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// MIXED: %[[SAND_CALLEE]] = OpFunction
// MIXED-NOT: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// MIXED: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// MIXED: %[[MOSS_CALLEE]] = OpFunction
// MIXED-NOT: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// MIXED: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
float4 mixed(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (variant != 0)
    {
        color = mossColor;
        sampler = mossSampler;
    }
    else
    {
        color = sandColor;
        sampler = sandSampler;
    }
    SamplerState fine = select(uv.x > 0.5, mossSampler, sandSampler);
    return sampleTwice(color, sampler, fine, uv);
}

// `nested` replaces the texture inside one branch of the `if` that assigns the pair. The block
// after the outer `if` receives the pair from the inner merge, whose own choice has two
// alternatives, or from the other branch. There are three joint alternatives, held in one
// integer: 0 for the sand pair, 1 for the moss pair and 2 for the sand texture with the moss
// sampler. The call has three copies under one switch.
// NESTED: %[[OUTER:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// NESTED: OpBranchConditional %[[OUTER]] %[[THEN:[^ ]+]] %[[ELSE:[^ ]+]]{{( |$)}}
// NESTED: %[[THEN]] = OpLabel
// NESTED: %[[INNER:[^ ]+]] = OpFOrdGreaterThan %bool {{[^ ]+}} %float_0_5{{( |$)}}
// NESTED: %[[KEPT:[^ ]+]] = OpLogicalNot %bool %[[INNER]]{{( |$)}}
// NESTED: %[[REPLACED:[^ ]+]] = OpLogicalNot %bool %[[KEPT]]{{( |$)}}
// NESTED: %[[THEN_PAIR:[^ ]+]] = OpSelect %uint %[[REPLACED]] %uint_2 %uint_1{{( |$)}}
// NESTED: %[[ELSE]] = OpLabel
// NESTED: %[[FINAL:[^ ]+]] = OpPhi %uint %[[THEN_PAIR]] %[[THEN]] %uint_0 %[[ELSE]]{{$}}
// NESTED-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// NESTED: OpSwitch %[[FINAL]] %[[SAND_MOSS:[^ ]+]] 0 %[[SAND_SAND:[^ ]+]] 1 %[[MOSS_MOSS:[^ ]+]]{{$}}
// NESTED: %[[SAND_MOSS]] = OpLabel
// NESTED: %[[S2:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// NESTED: OpFunctionCall %v4float %[[SAND_CALLEE:[^ ]+]] %[[S2]]{{( |$)}}
// NESTED: %[[SAND_SAND]] = OpLabel
// NESTED: %[[S0:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// NESTED: OpFunctionCall %v4float %[[SAND_CALLEE]] %[[S0]]{{( |$)}}
// NESTED: %[[MOSS_MOSS]] = OpLabel
// NESTED: %[[S1:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// NESTED: OpFunctionCall %v4float %[[MOSS_CALLEE:[^ ]+]] %[[S1]]{{( |$)}}
// NESTED-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// NESTED: %[[SAND_CALLEE]] = OpFunction
// NESTED-NOT: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// NESTED: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// NESTED: %[[MOSS_CALLEE]] = OpFunction
// NESTED-NOT: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// NESTED: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
float4 nested(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (variant != 0)
    {
        color = mossColor;
        sampler = mossSampler;
        if (uv.x > 0.5)
            color = sandColor;
    }
    else
    {
        color = sandColor;
        sampler = sandSampler;
    }
    return samplePair(color, sampler, uv);
}

// `chosenOperand` assigns the pair in the two branches of one `if`, but one branch passes a
// texture that a select chose. That branch contributes two of the three joint alternatives of
// the block after the `if`, which have the same numbers as in `nested`. With only the two
// branches as alternatives, the texture of one copy would be wrong.
// CHOSEN: %[[OUTER:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// CHOSEN: OpBranchConditional %[[OUTER]] %[[THEN:[^ ]+]] %[[ELSE:[^ ]+]]{{( |$)}}
// CHOSEN: %[[THEN]] = OpLabel
// CHOSEN: %[[INNER:[^ ]+]] = OpFOrdGreaterThan %bool {{[^ ]+}} %float_0_5{{( |$)}}
// CHOSEN: %[[IS_SAND:[^ ]+]] = OpLogicalNot %bool %[[INNER]]{{( |$)}}
// CHOSEN: %[[THEN_PAIR:[^ ]+]] = OpSelect %uint %[[IS_SAND]] %uint_2 %uint_1{{( |$)}}
// CHOSEN: %[[ELSE]] = OpLabel
// CHOSEN: %[[FINAL:[^ ]+]] = OpPhi %uint %[[THEN_PAIR]] %[[THEN]] %uint_0 %[[ELSE]]{{$}}
// CHOSEN-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CHOSEN: OpSwitch %[[FINAL]] %[[SAND_MOSS:[^ ]+]] 0 %[[SAND_SAND:[^ ]+]] 1 %[[MOSS_MOSS:[^ ]+]]{{$}}
// CHOSEN: %[[SAND_MOSS]] = OpLabel
// CHOSEN: %[[S2:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// CHOSEN: OpFunctionCall %v4float %[[SAND_CALLEE:[^ ]+]] %[[S2]]{{( |$)}}
// CHOSEN: %[[SAND_SAND]] = OpLabel
// CHOSEN: %[[S0:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// CHOSEN: OpFunctionCall %v4float %[[SAND_CALLEE]] %[[S0]]{{( |$)}}
// CHOSEN: %[[MOSS_MOSS]] = OpLabel
// CHOSEN: %[[S1:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// CHOSEN: OpFunctionCall %v4float %[[MOSS_CALLEE:[^ ]+]] %[[S1]]{{( |$)}}
// CHOSEN-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// CHOSEN: %[[SAND_CALLEE]] = OpFunction
// CHOSEN-NOT: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// CHOSEN: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// CHOSEN: %[[MOSS_CALLEE]] = OpFunction
// CHOSEN-NOT: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// CHOSEN: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
float4 chosenOperand(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (variant != 0)
    {
        color = select(uv.x > 0.5, mossColor, sandColor);
        sampler = mossSampler;
    }
    else
    {
        color = sandColor;
        sampler = sandSampler;
    }
    return samplePair(color, sampler, uv);
}

// `subset` assigns a texture and a sampler in a `switch` with four cases, which give four joint
// alternatives held in one integer. The call that takes both is copied four times. Each of the
// two later samples uses only one of the two resources and is copied twice: the alternatives
// that give it the same resource share an arm, and the integer is reduced to a Boolean that
// names the resource.
// SUBSET: OpSwitch {{[^ ]+}} %[[CASE_REST:[^ ]+]] 0 %[[CASE_0:[^ ]+]] 1 %[[CASE_1:[^ ]+]] 2 %[[CASE_2:[^ ]+]]{{$}}
// SUBSET: %[[CALL_PAIR:[^ ]+]] = OpPhi %uint %uint_3 %[[CASE_0]] %uint_2 %[[CASE_1]] %uint_1 %[[CASE_2]] %uint_0 %[[CASE_REST]]{{$}}
// SUBSET: OpSwitch %[[CALL_PAIR]] %[[MOSS_MOSS:[^ ]+]] 0 %[[SAND_SAND:[^ ]+]] 1 %[[SAND_MOSS:[^ ]+]] 2 %[[MOSS_SAND:[^ ]+]]{{$}}
// SUBSET: %[[MOSS_MOSS]] = OpLabel
// SUBSET: %[[S3:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SUBSET: OpFunctionCall %v4float %[[MOSS_CALLEE:[^ ]+]] %[[S3]]{{( |$)}}
// SUBSET: %[[SAND_SAND]] = OpLabel
// SUBSET: %[[S0:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SUBSET: OpFunctionCall %v4float %[[SAND_CALLEE:[^ ]+]] %[[S0]]{{( |$)}}
// SUBSET: %[[SAND_MOSS]] = OpLabel
// SUBSET: %[[S1:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SUBSET: OpFunctionCall %v4float %[[SAND_CALLEE]] %[[S1]]{{( |$)}}
// SUBSET: %[[MOSS_SAND]] = OpLabel
// SUBSET: %[[S2:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SUBSET: OpFunctionCall %v4float %[[MOSS_CALLEE]] %[[S2]]{{( |$)}}
// SUBSET-NOT: Op{{(BranchConditional|Switch|FunctionCall|ImageSampleExplicitLod)}}
// SUBSET: %[[IS_2:[^ ]+]] = OpIEqual %bool %[[CALL_PAIR]] %uint_2{{( |$)}}
// SUBSET: %[[IS_3:[^ ]+]] = OpIEqual %bool %[[CALL_PAIR]] %uint_3{{( |$)}}
// SUBSET: %[[NOT_2:[^ ]+]] = OpLogicalNot %bool %[[IS_2]]{{( |$)}}
// SUBSET: %[[TEXTURE_IS_SAND:[^ ]+]] = OpSelect %bool %[[IS_3]] %false %[[NOT_2]]{{( |$)}}
// SUBSET: OpBranchConditional %[[TEXTURE_IS_SAND]] %[[SAND_TEXTURE:[^ ]+]] %[[MOSS_TEXTURE:[^ ]+]]{{( |$)}}
// SUBSET: %[[SAND_TEXTURE]] = OpLabel
// SUBSET: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SUBSET: OpImageSampleExplicitLod {{[^ ]+}} {{[^ ]+}} {{[^ ]+}} Lod %float_1{{( |$)}}
// SUBSET: %[[MOSS_TEXTURE]] = OpLabel
// SUBSET: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SUBSET: OpImageSampleExplicitLod {{[^ ]+}} {{[^ ]+}} {{[^ ]+}} Lod %float_1{{( |$)}}
// SUBSET-NOT: Op{{(BranchConditional|Switch|FunctionCall|ImageSampleExplicitLod)}}
// SUBSET: %[[IS_1:[^ ]+]] = OpIEqual %bool %[[CALL_PAIR]] %uint_1{{( |$)}}
// SUBSET: %[[NOT_1:[^ ]+]] = OpLogicalNot %bool %[[IS_1]]{{( |$)}}
// SUBSET: %[[SAND_UNLESS_3:[^ ]+]] = OpSelect %bool %[[IS_2]] %true %[[NOT_1]]{{( |$)}}
// SUBSET: %[[SAMPLER_IS_SAND:[^ ]+]] = OpSelect %bool %[[IS_3]] %false %[[SAND_UNLESS_3]]{{( |$)}}
// SUBSET: OpBranchConditional %[[SAMPLER_IS_SAND]] %[[SAND_SAMPLER:[^ ]+]] %[[MOSS_SAMPLER:[^ ]+]]{{( |$)}}
// SUBSET: %[[SAND_SAMPLER]] = OpLabel
// SUBSET: OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// SUBSET: OpImageSampleExplicitLod {{[^ ]+}} {{[^ ]+}} {{[^ ]+}} Lod %float_2{{( |$)}}
// SUBSET: %[[MOSS_SAMPLER]] = OpLabel
// SUBSET: OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// SUBSET: OpImageSampleExplicitLod {{[^ ]+}} {{[^ ]+}} {{[^ ]+}} Lod %float_2{{( |$)}}
// SUBSET-NOT: Op{{(BranchConditional|Switch|FunctionCall)}}
// SUBSET: %[[MOSS_CALLEE]] = OpFunction
// SUBSET-NOT: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// SUBSET: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SUBSET: %[[SAND_CALLEE]] = OpFunction
// SUBSET-NOT: OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// SUBSET: OpLoad {{[^ ]+}} %sandColor{{( |$)}}
float4 subset(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    switch (variant)
    {
    case 0:
        color = mossColor;
        sampler = mossSampler;
        break;
    case 1:
        color = mossColor;
        sampler = sandSampler;
        break;
    case 2:
        color = sandColor;
        sampler = mossSampler;
        break;
    default:
        color = sandColor;
        sampler = sandSampler;
        break;
    }
    return samplePair(color, sampler, uv) + color.SampleLevel(mossSampler, uv, 1) +
           mossColor.SampleLevel(sampler, uv, 2);
}
