// Check that the debug type records of a struct describe the layout of the storage that holds it.
//
// `Params` is used in a constant buffer (std140), in a structured buffer (std430) and as a
// local (no explicit layout). Each use gets its own SPIR-V struct type and its own
// DebugTypeComposite. The Offset of every DebugTypeMember (in bits) must equal the `Offset`
// decoration of the same member (in bytes). Sizes are the size of the member's type, where a
// struct, array or matrix counts as its stride, so that a debugger can step through arrays:
// NonSemantic.Shader.DebugInfo.100 has no stride operand.
//
// The source of this file is embedded in the output, so checks for decorations are anchored to
// the start of a line, where the comments here cannot match them.

//TEST:SIMPLE(filecheck=CHECK):-target spirv-asm -entry main -stage compute -O0 -g2 -matrix-layout-row-major

struct Inner
{
    float a;
    float2 b;
};

struct Params
{
    float scale;
    float2 offset;
    float4x3 transform;
    bool enable;
    float values[3];
    Inner inner;
    float last;
};

ConstantBuffer<Params> gUniformParams;
StructuredBuffer<Params> gItems;
RWStructuredBuffer<float4> gOut;

cbuffer Placed
{
    float placedA : packoffset(c1.y);
    float4 placedB : packoffset(c3);
};

cbuffer Reordered
{
    float first : packoffset(c0.x);
    float4 second : packoffset(c1);
    float third : packoffset(c0.y);
    float4 fourth : packoffset(c2);
};

// `Rec` is the block of `gRec` and also a member of `gHolder`'s block. A SPIR-V block cannot be
// a member of another struct, so legalization gives `gRec` a block that wraps `Rec_std140`.
struct Rec
{
    float a;
    float3 v;
    float last;
};
struct Holder
{
    float head;
    Rec rec;
};
ConstantBuffer<Rec> gRec;
ConstantBuffer<Holder> gHolder;

[numthreads(1, 1, 1)]
void main(uint3 id: SV_DispatchThreadID)
{
    Params local = gItems[id.x];
    local.scale += gUniformParams.scale;
    float3 m = mul(float4(local.offset, local.values[1], local.inner.b.y), local.transform);
    if (local.enable)
        m *= local.inner.a;
    gOut[id.x] = float4(m, local.scale + local.last) + placedA * placedB;
    gOut[id.x + 2] = first * second + third * fourth;
    gOut[id.x + 1] = float4(gRec.v * gRec.a, gRec.last + gHolder.rec.last + gHolder.head);
}

// CHECK-DAG: [[N_OFFSET:%[0-9]+]] = OpString "offset"
// CHECK-DAG: [[N_TRANSFORM:%[0-9]+]] = OpString "transform"
// CHECK-DAG: [[N_ENABLE:%[0-9]+]] = OpString "enable"
// CHECK-DAG: [[N_VALUES:%[0-9]+]] = OpString "values"
// CHECK-DAG: [[N_INNER:%[0-9]+]] = OpString "inner"
// CHECK-DAG: [[N_B:%[0-9]+]] = OpString "b"
// CHECK-DAG: [[N_LAST:%[0-9]+]] = OpString "last"
// CHECK-DAG: [[N_PLACED_A:%[0-9]+]] = OpString "placedA"
// CHECK-DAG: [[N_PLACED_B:%[0-9]+]] = OpString "placedB"

// The constant buffer uses std140: offsets 8, 16, 80, 96, 144 and 160, a 64-byte matrix (four
// rows with a 16-byte stride), a 48-byte array (three elements with a 16-byte stride) and a
// 176-byte struct (164 bytes rounded up to 16).
//
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 1 Offset 8{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 2 Offset 16{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 2 MatrixStride 16{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 3 Offset 80{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 4 Offset 96{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 5 Offset 144{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std140 6 Offset 160{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Inner_std140 1 Offset 8{{$}}
//
// CHECK-DAG: [[C_VALUES:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_VALUES]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_768 %uint_384 %uint_0
// CHECK-DAG: [[C_INNER:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_INNER]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_1152 %uint_128 %uint_0
// CHECK-DAG: [[C_LAST:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_LAST]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_1280 %uint_32 %uint_0
// CHECK-DAG: DebugTypeComposite %{{[0-9]+}} %uint_1 %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %uint_1408 %uint_131072 %{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} [[C_VALUES]] [[C_INNER]] [[C_LAST]]{{$}}

// The structured buffer uses std430: offsets 8, 16, 80, 84, 96 and 112. The matrix covers 60
// bytes (four rows with a 16-byte stride, the last one 12 bytes) and declares its stride of 64,
// after which std430 realigns to 16. The array is 12 bytes. The members end at byte 116, but
// the buffer's elements are 128 bytes apart, and the composite declares 128.
//
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 1 Offset 8{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 2 Offset 16{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 2 MatrixStride 16{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 3 Offset 80{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 4 Offset 84{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 5 Offset 96{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Params_std430 6 Offset 112{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %Inner_std430 1 Offset 8{{$}}
// CHECK-DAG: {{^}}OpDecorate %_runtimearr_Params_std430 ArrayStride 128{{$}}
//
// CHECK-DAG: [[S_VALUES:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_VALUES]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_672 %uint_96 %uint_0
// CHECK-DAG: [[S_INNER:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_INNER]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_768 %uint_128 %uint_0
// CHECK-DAG: [[S_LAST:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_LAST]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_896 %uint_32 %uint_0
// CHECK-DAG: DebugTypeComposite %{{[0-9]+}} %uint_1 %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %uint_1024 %uint_131072 %{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} [[S_VALUES]] [[S_INNER]] [[S_LAST]]{{$}}

// `offset`, `transform` and `enable` have the same placement and size in both buffer layouts,
// so each appears twice.
//
// CHECK-DAG: DebugTypeMember [[N_OFFSET]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_64 %uint_64 %uint_0
// CHECK-DAG: DebugTypeMember [[N_OFFSET]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_64 %uint_64 %uint_0
// CHECK-DAG: DebugTypeMember [[N_TRANSFORM]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_128 %uint_512 %uint_0
// CHECK-DAG: DebugTypeMember [[N_TRANSFORM]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_128 %uint_512 %uint_0
// CHECK-DAG: DebugTypeMember [[N_ENABLE]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_640 %uint_32 %uint_0
// CHECK-DAG: DebugTypeMember [[N_ENABLE]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_640 %uint_32 %uint_0

// The local has no explicit layout and keeps natural offsets 4, 12, 60, 64, 76 and 88.
//
// CHECK-DAG: [[L_OFFSET:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_OFFSET]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_32 %uint_64 %uint_0
// CHECK-DAG: [[L_TRANSFORM:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_TRANSFORM]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_96 %uint_384 %uint_0
// CHECK-DAG: [[L_ENABLE:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_ENABLE]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_480 %uint_32 %uint_0
// CHECK-DAG: [[L_VALUES:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_VALUES]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_512 %uint_96 %uint_0
// CHECK-DAG: [[L_INNER:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_INNER]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_608 %uint_96 %uint_0
// CHECK-DAG: [[L_LAST:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_LAST]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_704 %uint_32 %uint_0
// CHECK-DAG: DebugTypeComposite %{{[0-9]+}} %uint_1 %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %uint_736 %uint_131072 %{{[0-9]+}} [[L_OFFSET]] [[L_TRANSFORM]] [[L_ENABLE]] [[L_VALUES]] [[L_INNER]] [[L_LAST]]{{$}}

// The nested struct follows the same rule: `b` is at byte 8 in both buffer layouts and at byte 4
// in the local.
//
// CHECK-DAG: DebugTypeMember [[N_B]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_64 %uint_64 %uint_0
// CHECK-DAG: DebugTypeMember [[N_B]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_64 %uint_64 %uint_0
// CHECK-DAG: DebugTypeMember [[N_B]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_32 %uint_64 %uint_0

// A `packoffset` places a member of a constant buffer, and its debug offset follows it:
// c1.y is byte 20, c3 is byte 48.
//
// CHECK-DAG: {{^}}OpMemberDecorate %SLANG_ParameterGroup_Placed_std140 0 Offset 20{{$}}
// CHECK-DAG: {{^}}OpMemberDecorate %SLANG_ParameterGroup_Placed_std140 1 Offset 48{{$}}
// CHECK-DAG: [[PLACED_A:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_PLACED_A]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_160 %uint_32 %uint_0
// CHECK-DAG: [[PLACED_B:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_PLACED_B]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_384 %uint_128 %uint_0
// CHECK-DAG: DebugTypeComposite {{.*}} %uint_512 %uint_131072 [[PLACED_A]] [[PLACED_B]]{{$}}

// The wrapper block of `gRec` is laid out like the block it wraps: `Rec_std140` (`v` at 16,
// `last` at 28) declares its 32-byte stride, and the wrapper's single member and the wrapper
// itself declare the same 32 bytes, as does `Rec` as a member of `Holder_std140` at byte 16.
//
// CHECK-DAG: [[N_V:%[0-9]+]] = OpString "v"
// CHECK-DAG: [[N_REC:%[0-9]+]] = OpString "rec"
// CHECK-DAG: [[REC_V:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_V]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_128 %uint_96 %uint_0
// CHECK-DAG: [[REC_LAST:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember [[N_LAST]] %{{[0-9]+}} %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_224 %uint_32 %uint_0
// CHECK-DAG: [[REC:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeComposite %{{[0-9]+}} %uint_1 %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %uint_256 %uint_131072 %{{[0-9]+}} [[REC_V]] [[REC_LAST]]{{$}}
// CHECK-DAG: [[WRAPPED:%[0-9]+]] = OpExtInst %void %{{[0-9]+}} DebugTypeMember %{{[0-9]+}} [[REC]] %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_0 %uint_256 %uint_0
// CHECK-DAG: DebugTypeComposite %{{[0-9]+}} %uint_1 %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %{{[0-9]+}} %{{[0-9]+}} %uint_256 %uint_131072 [[WRAPPED]]{{$}}
// CHECK-DAG: DebugTypeMember [[N_REC]] [[REC]] %{{[0-9]+}} %uint_{{[0-9]+}} %uint_{{[0-9]+}} %uint_128 %uint_256 %uint_0

// The third field fills a gap in the first register. The block ends after c2 at byte 48.
// CHECK-DAG: [[REORDERED_NAME:%[0-9]+]] = OpString "SLANG_ParameterGroup_Reordered_std140"
// CHECK-DAG: DebugTypeComposite [[REORDERED_NAME]] {{.*}} %uint_384 %uint_131072
