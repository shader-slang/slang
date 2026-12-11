//TEST:SIMPLE(filecheck=PARTLY): -target spirv-asm -stage fragment -entry partlyChosen -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=CARRIED): -target spirv-asm -stage fragment -entry carriedPair -O0 -validate-ir -validate-ir-detailed
//TEST:SIMPLE(filecheck=MERGED): -target spirv-asm -stage fragment -entry mergedIndex -O0 -validate-ir -validate-ir-detailed

// A combined texture-sampler is constructed from a texture and a sampler. Its alternatives are
// the combinations that the choices of those two operands allow, not one per combination of
// their recipes.

Sampler2D<float4> sandPair;
Texture2D<float4> mossColor;
Texture2D<float4> sandColor;
SamplerState mossSampler;
SamplerState sandSampler;
Texture2D<float4> mossPatches[4];
Texture2D<float4> sandPatches[4];
cbuffer Settings
{
    uint variant;
    uint patch;
};

// `partlyChosen` assigns a texture and a sampler in a `switch` with four cases, then combines
// the texture with a sampler selected on an unrelated condition. The four alternatives of the
// switch give the texture only two recipes, so the pair has two times two alternatives, not
// four times two: its sample has four copies under one switch. The integer of the switch is
// reduced to the texture it names (values 2 and 3 are the moss texture) and combined with the
// unrelated condition. The checks follow each of the four values to the texture and the sampler
// of its copy. The later sample of the texture with its own sampler has the four alternatives
// of the switch.
// PARTLY: OpSwitch {{[^ ]+}} %[[CASE_REST:[^ ]+]] 0 %[[CASE_0:[^ ]+]] 1 %[[CASE_1:[^ ]+]] 2 %[[CASE_2:[^ ]+]]{{$}}
// PARTLY: %[[JOINT:[^ ]+]] = OpPhi %uint %uint_3 %[[CASE_0]] %uint_2 %[[CASE_1]] %uint_1 %[[CASE_2]] %uint_0 %[[CASE_REST]]{{$}}
// PARTLY: %[[UNRELATED_IS_MOSS:[^ ]+]] = OpFOrdGreaterThan %bool {{[^ ]+}} %float_0_5{{( |$)}}
// PARTLY: %[[UNRELATED_IS_SAND:[^ ]+]] = OpLogicalNot %bool %[[UNRELATED_IS_MOSS]]{{( |$)}}
// PARTLY: %[[SAND_PAIRS:[^ ]+]] = OpSelect %uint %[[UNRELATED_IS_SAND]] %uint_0 %uint_1{{( |$)}}
// PARTLY: %[[MOSS_PAIRS:[^ ]+]] = OpSelect %uint %[[UNRELATED_IS_SAND]] %uint_2 %uint_3{{( |$)}}
// PARTLY: %[[IS_2:[^ ]+]] = OpIEqual %bool %[[JOINT]] %uint_2{{( |$)}}
// PARTLY: %[[UNLESS_3:[^ ]+]] = OpSelect %uint %[[IS_2]] %[[MOSS_PAIRS]] %[[SAND_PAIRS]]{{( |$)}}
// PARTLY: %[[IS_3:[^ ]+]] = OpIEqual %bool %[[JOINT]] %uint_3{{( |$)}}
// PARTLY: %[[PAIR:[^ ]+]] = OpSelect %uint %[[IS_3]] %[[MOSS_PAIRS]] %[[UNLESS_3]]{{( |$)}}
// PARTLY-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// PARTLY: OpSwitch %[[PAIR]] %[[MOSS_SAND:[^ ]+]] 1 %[[SAND_MOSS:[^ ]+]] 0 %[[SAND_SAND:[^ ]+]] 3 %[[MOSS_MOSS:[^ ]+]]{{$}}
// PARTLY: %[[MOSS_SAND]] = OpLabel
// PARTLY-DAG: %[[MS_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// PARTLY-DAG: %[[MS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// PARTLY: %[[MS_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[MS_TEXTURE]] %[[MS_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[MS_PAIR]] {{[^ ]+}} Lod %float_0{{( |$)}}
// PARTLY: %[[SAND_MOSS]] = OpLabel
// PARTLY-DAG: %[[SM_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// PARTLY-DAG: %[[SM_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// PARTLY: %[[SM_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[SM_TEXTURE]] %[[SM_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[SM_PAIR]] {{[^ ]+}} Lod %float_0{{( |$)}}
// PARTLY: %[[SAND_SAND]] = OpLabel
// PARTLY-DAG: %[[SS_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// PARTLY-DAG: %[[SS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// PARTLY: %[[SS_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[SS_TEXTURE]] %[[SS_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[SS_PAIR]] {{[^ ]+}} Lod %float_0{{( |$)}}
// PARTLY: %[[MOSS_MOSS]] = OpLabel
// PARTLY-DAG: %[[MM_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// PARTLY-DAG: %[[MM_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// PARTLY: %[[MM_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[MM_TEXTURE]] %[[MM_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[MM_PAIR]] {{[^ ]+}} Lod %float_0{{( |$)}}
// PARTLY-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// PARTLY: %[[IS_1:[^ ]+]] = OpIEqual %bool %[[JOINT]] %uint_1{{( |$)}}
// PARTLY: %[[OWN_01:[^ ]+]] = OpSelect %uint %[[IS_1]] %uint_1 %uint_0{{( |$)}}
// PARTLY: %[[OWN_012:[^ ]+]] = OpSelect %uint %[[IS_2]] %uint_2 %[[OWN_01]]{{( |$)}}
// PARTLY: %[[OWN:[^ ]+]] = OpSelect %uint %[[IS_3]] %uint_3 %[[OWN_012]]{{( |$)}}
// PARTLY: OpSwitch %[[OWN]] %[[OWN_3:[^ ]+]] 0 %[[OWN_0:[^ ]+]] 1 %[[OWN_1:[^ ]+]] 2 %[[OWN_2:[^ ]+]]{{$}}
// PARTLY: %[[OWN_3]] = OpLabel
// PARTLY-DAG: %[[O3_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// PARTLY-DAG: %[[O3_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// PARTLY: %[[O3_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[O3_TEXTURE]] %[[O3_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[O3_PAIR]] {{[^ ]+}} Lod %float_1{{( |$)}}
// PARTLY: %[[OWN_0]] = OpLabel
// PARTLY-DAG: %[[O0_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// PARTLY-DAG: %[[O0_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// PARTLY: %[[O0_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[O0_TEXTURE]] %[[O0_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[O0_PAIR]] {{[^ ]+}} Lod %float_1{{( |$)}}
// PARTLY: %[[OWN_1]] = OpLabel
// PARTLY-DAG: %[[O1_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %sandColor{{( |$)}}
// PARTLY-DAG: %[[O1_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// PARTLY: %[[O1_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[O1_TEXTURE]] %[[O1_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[O1_PAIR]] {{[^ ]+}} Lod %float_1{{( |$)}}
// PARTLY: %[[OWN_2]] = OpLabel
// PARTLY-DAG: %[[O2_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %mossColor{{( |$)}}
// PARTLY-DAG: %[[O2_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// PARTLY: %[[O2_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[O2_TEXTURE]] %[[O2_SAMPLER]]{{( |$)}}
// PARTLY: OpImageSampleExplicitLod {{[^ ]+}} %[[O2_PAIR]] {{[^ ]+}} Lod %float_1{{( |$)}}
// PARTLY-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
float4 partlyChosen(float2 uv : TEXCOORD) : SV_Target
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
    SamplerState unrelated = select(uv.x > 0.5, mossSampler, sandSampler);
    Sampler2D<float4> pair = __makeCombinedTextureSampler(color, unrelated);
    return pair.SampleLevel(uv, 0) + color.SampleLevel(sampler, uv, 1);
}

// `carriedPair` combines an array element and a sampler that one `if` assigned, each arm with
// its own index, and then keeps or replaces the pair in a loop. The pair has the two
// alternatives of the `if`, so the loop header receives two alternatives from it and one from
// the replacement, and the sample after the loop has three copies under one switch. The checks
// follow the condition of the `if` and the replacement to the selector values, and each value
// to the resources of its copy.
// CARRIED: %[[IS_MOSS:[^ ]+]] = OpINotEqual %bool {{[^ ]+}} %uint_0{{( |$)}}
// CARRIED: %[[IS_SAND:[^ ]+]] = OpLogicalNot %bool %[[IS_MOSS]]{{( |$)}}
// CARRIED: %[[MOSS_CHOSEN:[^ ]+]] = OpLogicalNot %bool %[[IS_SAND]]{{( |$)}}
// CARRIED: %[[INITIAL:[^ ]+]] = OpSelect %uint %[[MOSS_CHOSEN]] %uint_4 %uint_1{{( |$)}}
// CARRIED: %[[FINAL:[^ ]+]] = OpPhi %uint %[[NEXT:[^ ]+]] {{[^ ]+}} %[[INITIAL]] {{[^ ]+}}{{$}}
// CARRIED: OpLoopMerge
// CARRIED-NOT: OpImageSampleExplicitLod
// CARRIED: %[[REPLACE:[^ ]+]] = OpFOrdGreaterThan %bool
// CARRIED: OpBranchConditional %[[REPLACE]] %[[YES:[^ ]+]] %[[NO:[^ ]+]]
// CARRIED: %[[NEXT]] = OpPhi %uint %uint_0 %[[YES]] %[[FINAL]] %[[NO]]{{$}}
// CARRIED-NOT: OpImageSampleExplicitLod
// CARRIED-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// CARRIED: OpSwitch %[[FINAL]] %[[MOSS:[^ ]+]] 0 %[[REPLACED:[^ ]+]] 1 %[[SAND:[^ ]+]]{{$}}
// CARRIED: %[[MOSS]] = OpLabel
// CARRIED: %[[MOSS_ELEMENT:[^ ]+]] = OpAccessChain {{[^ ]+}} %mossPatches {{[^ ]+}}{{( |$)}}
// CARRIED: %[[MOSS_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %[[MOSS_ELEMENT]]{{( |$)}}
// CARRIED: %[[MOSS_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %mossSampler{{( |$)}}
// CARRIED: %[[MOSS_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[MOSS_TEXTURE]] %[[MOSS_SAMPLER]]{{( |$)}}
// CARRIED: OpImageSampleExplicitLod {{[^ ]+}} %[[MOSS_PAIR]]{{( |$)}}
// CARRIED-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// CARRIED: %[[REPLACED]] = OpLabel
// CARRIED: %[[REPLACEMENT:[^ ]+]] = OpLoad {{[^ ]+}} %sandPair{{( |$)}}
// CARRIED: OpImageSampleExplicitLod {{[^ ]+}} %[[REPLACEMENT]]{{( |$)}}
// CARRIED-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
// CARRIED: %[[SAND]] = OpLabel
// CARRIED: %[[SAND_ELEMENT:[^ ]+]] = OpAccessChain {{[^ ]+}} %sandPatches {{[^ ]+}}{{( |$)}}
// CARRIED: %[[SAND_TEXTURE:[^ ]+]] = OpLoad {{[^ ]+}} %[[SAND_ELEMENT]]{{( |$)}}
// CARRIED: %[[SAND_SAMPLER:[^ ]+]] = OpLoad {{[^ ]+}} %sandSampler{{( |$)}}
// CARRIED: %[[SAND_PAIR:[^ ]+]] = OpSampledImage {{[^ ]+}} %[[SAND_TEXTURE]] %[[SAND_SAMPLER]]{{( |$)}}
// CARRIED: OpImageSampleExplicitLod {{[^ ]+}} %[[SAND_PAIR]]{{( |$)}}
// CARRIED-NOT: Op{{(BranchConditional|Switch|ImageSampleExplicitLod)}}
float4 carriedPair(float2 uv : TEXCOORD) : SV_Target
{
    Texture2D<float4> color;
    SamplerState sampler;
    if (variant != 0)
    {
        color = mossPatches[patch];
        sampler = mossSampler;
    }
    else
    {
        color = sandPatches[patch + 1];
        sampler = sandSampler;
    }
    Sampler2D<float4> pair = __makeCombinedTextureSampler(color, sampler);
    for (uint i = 0; i < patch; i++)
    {
        if (uv.x > float(i))
            pair = sandPair;
    }
    return pair.SampleLevel(uv, 0);
}

// `mergedIndex` assigns a combined texture-sampler and a sampler in a `switch` with four cases.
// The select puts both into one selection graph, so they share one integer. The combined value
// has two recipes, one per sampler, and each is given by two of the four joint alternatives.
// `Load` uses only the texture, so both recipes project to the same array, and their index
// payloads are merged: the index of the recipe with the moss sampler is taken when the integer
// names either of its two alternatives. The checks follow every case to its selector value and
// to the index of its recipe, and the two comparisons to the element that is loaded.
// MERGED: OpSwitch {{[^ ]+}} %[[CASE_REST:[^ ]+]] 0 %[[CASE_0:[^ ]+]] 1 %[[CASE_1:[^ ]+]] 2 %[[CASE_2:[^ ]+]]{{$}}
// MERGED: %[[CASE_REST]] = OpLabel
// MERGED: %[[PLUS_3:[^ ]+]] = OpIAdd %uint {{[^ ]+}} %uint_3{{( |$)}}
// MERGED: %[[CASE_0]] = OpLabel
// MERGED: %[[BASE:[^ ]+]] = OpLoad %uint {{[^ ]+}}{{( |$)}}
// MERGED: %[[CASE_1]] = OpLabel
// MERGED: %[[PLUS_1:[^ ]+]] = OpIAdd %uint {{[^ ]+}} %uint_1{{( |$)}}
// MERGED: %[[CASE_2]] = OpLabel
// MERGED: %[[PLUS_2:[^ ]+]] = OpIAdd %uint {{[^ ]+}} %uint_2{{( |$)}}
// MERGED: %[[JOINT:[^ ]+]] = OpPhi %uint %uint_3 %[[CASE_0]] %uint_2 %[[CASE_1]] %uint_1 %[[CASE_2]] %uint_0 %[[CASE_REST]]{{$}}
// MERGED-DAG: %[[SAND_PATCH:[^ ]+]] = OpPhi %uint %uint_0 %[[CASE_0]] %uint_0 %[[CASE_1]] %[[PLUS_2]] %[[CASE_2]] %[[PLUS_3]] %[[CASE_REST]]{{$}}
// MERGED-DAG: %[[MOSS_PATCH:[^ ]+]] = OpPhi %uint %[[BASE]] %[[CASE_0]] %[[PLUS_1]] %[[CASE_1]] %uint_0 %[[CASE_2]] %uint_0 %[[CASE_REST]]{{$}}
// MERGED-COUNT-4: OpImageSampleExplicitLod
// MERGED: %[[IS_2:[^ ]+]] = OpIEqual %bool %[[JOINT]] %uint_2{{( |$)}}
// MERGED: %[[IS_3:[^ ]+]] = OpIEqual %bool %[[JOINT]] %uint_3{{( |$)}}
// MERGED-NEXT: %[[HAS_MOSS_SAMPLER:[^ ]+]] = OpLogicalOr %bool %[[IS_2]] %[[IS_3]]{{( |$)}}
// MERGED-NEXT: %[[INDEX:[^ ]+]] = OpSelect %uint %[[HAS_MOSS_SAMPLER]] %[[MOSS_PATCH]] %[[SAND_PATCH]]{{( |$)}}
// MERGED: %[[ELEMENT:[^ ]+]] = OpAccessChain {{[^ ]+}} %mossPatches %[[INDEX]]{{( |$)}}
// MERGED: %[[IMAGE:[^ ]+]] = OpLoad {{[^ ]+}} %[[ELEMENT]]{{( |$)}}
// MERGED: OpImageFetch {{[^ ]+}} %[[IMAGE]]{{( |$)}}
// MERGED-NOT: OpImageFetch
float4 mergedIndex(float2 uv : TEXCOORD) : SV_Target
{
    Sampler2D<float4> pair;
    SamplerState sampler;
    switch (variant)
    {
    case 0:
        pair = __makeCombinedTextureSampler(mossPatches[patch], mossSampler);
        sampler = mossSampler;
        break;
    case 1:
        pair = __makeCombinedTextureSampler(mossPatches[patch + 1], mossSampler);
        sampler = sandSampler;
        break;
    case 2:
        pair = __makeCombinedTextureSampler(mossPatches[patch + 2], sandSampler);
        sampler = mossSampler;
        break;
    default:
        pair = __makeCombinedTextureSampler(mossPatches[patch + 3], sandSampler);
        sampler = sandSampler;
        break;
    }
    Sampler2D<float4> eitherPair =
        uv.x > 0.5 ? pair : __makeCombinedTextureSampler(sandColor, sampler);
    return eitherPair.SampleLevel(uv, 0) + pair.Load(int3(1, 2, 0));
}
