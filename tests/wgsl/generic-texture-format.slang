//TEST:SIMPLE(filecheck=CHECK): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPV): -target spirv -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=UNK): -target spirv -entry computeMain -stage compute -default-image-format-unknown

// A storage texture whose element type is a generic parameter gets its format from the
// specialized element type, the same as a texture declared with that element type.
// GitHub issue: https://github.com/shader-slang/slang/issues/15270

// A storage texture whose element type is only known after specialization.
struct Writer<T : ITexelElement>
{
    RWTexture2D<T> tex;
}

// wu4, wi4, wu1 and wi2 need the inference after specialization: without it they have no format.
// wf4, plainTex and passedTex are controls that already pass without it: a `float` element has no
// inferred format and the WGSL emitter falls back to rgba32float, and the two plain declarations
// get their `[format]` from the front end.
ParameterBlock<Writer<uint4>> wu4;
ParameterBlock<Writer<int4>> wi4;
ParameterBlock<Writer<float4>> wf4;
ParameterBlock<Writer<uint>> wu1;
ParameterBlock<Writer<int2>> wi2;

// The same declaration as a plain global.
RWTexture2D<uint4> plainTex;

// A concrete texture passed into a generic function.
RWTexture2D<int4> passedTex;

void write<T : ITexelElement>(RWTexture2D<T> tex, uint2 pos, T value)
{
    tex[pos] = value;
}

// CHECK-DAG: var wu4_tex_{{[0-9]+}} : texture_storage_2d<rgba32uint, read_write>;
// CHECK-DAG: var wi4_tex_{{[0-9]+}} : texture_storage_2d<rgba32sint, read_write>;
// CHECK-DAG: var wf4_tex_{{[0-9]+}} : texture_storage_2d<rgba32float, read_write>;
// CHECK-DAG: var wu1_tex_{{[0-9]+}} : texture_storage_2d<r32uint, read_write>;
// CHECK-DAG: var wi2_tex_{{[0-9]+}} : texture_storage_2d<rg32sint, read_write>;
// CHECK-DAG: var plainTex_{{[0-9]+}} : texture_storage_2d<rgba32uint, read_write>;
// CHECK-DAG: var passedTex_{{[0-9]+}} : texture_storage_2d<rgba32sint, read_write>;

// SPV-DAG: OpTypeImage %uint 2D 2 0 0 2 R32ui
// SPV-DAG: OpTypeImage %int 2D 2 0 0 2 Rg32i
// A `float` element gets no inferred format; only SPIR-V shows this, since WGSL spells both the
// fallback and an inferred rgba32f as rgba32float.
// SPV-DAG: OpTypeImage %float 2D 2 0 0 2 Unknown

// With -default-image-format-unknown nothing is inferred, for the generic fields or the plain
// declarations: every integer image keeps the Unknown format.
// UNK: OpCapability StorageImageWriteWithoutFormat
// UNK-NOT: {{R32ui|Rg32i|Rgba32ui|Rgba32i}}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain(uint3 id : SV_DispatchThreadID)
{
    wu4.tex[id.xy] = uint4(1, 2, 3, 4);
    wi4.tex[id.xy] = int4(1, 2, 3, 4);
    wf4.tex[id.xy] = float4(1, 2, 3, 4);
    wu1.tex[id.xy] = 1;
    wi2.tex[id.xy] = int2(1, 2);
    plainTex[id.xy] = uint4(1, 2, 3, 4);
    write(passedTex, id.xy, int4(1, 2, 3, 4));
}
