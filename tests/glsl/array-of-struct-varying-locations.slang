// An array of structs used as shader-stage IO is SoA-split by GLSL
// legalization: each leaf field becomes its own varying. Two things must
// hold for the split to be usable:
//  * every leaf gets its own Location, laid out element-major so that
//    `n[i].f` sits at `base + i*elementSize + fieldOffset`, matching
//    reflection (VUID-StandaloneSpirv-OpEntryPoint-08721 rejects any
//    overlap);
//  * writing a whole array/element to a stage output must lower through
//    the split leaves instead of crashing the emitters.
//
// This covers vertex outputs (struct return, `out` parameter, geometry
// stream `Append`), a fragment input with a runtime index, geometry inputs
// with the per-vertex dimension kept arrayed (struct-wrapped and bare, at
// vertex counts equal to and different from the user array length), hull
// control-point outputs (flat and nested), bare hull patch inputs (flat and
// nested), a domain patch-constant struct, an `inout` entry, nested arrays,
// a single-field struct, an all-system-value array (no Locations to
// disambiguate), an arrayed system value inside an element (clip distance
// stays one shared builtin), and mesh outputs of array-typedef element type
// (declared-unwritten and constant-indexed writes).

struct Nested
{
    float a;
    float b;
}

struct Mid
{
    Nested arr[2];
}

struct VSOut
{
    float4 pos : SV_Position;
    Nested n[2];
    Mid m;
}

// n occupies locations 0..3 (element-major), m.arr 4..7.

//TEST:SIMPLE(filecheck=VS_SPIRV): -target spirv-asm -entry vsMain -stage vertex
//TEST:SIMPLE(filecheck=VS_GLSL): -target glsl -entry vsMain -stage vertex
VSOut vsMain()
{
    VSOut o;
    o.pos = float4(0.0, 0.0, 0.0, 1.0);
    o.n[0] = Nested(1.0, 2.0);
    o.n[1] = Nested(3.0, 4.0);
    o.m.arr[0] = Nested(5.0, 6.0);
    o.m.arr[1] = Nested(7.0, 8.0);
    return o;
}

//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_n_0_a Location 0
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_n_0_b Location 1
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_n_1_a Location 2
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_n_1_b Location 3
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_m_arr_0_a Location 4
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_m_arr_0_b Location 5
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_m_arr_1_a Location 6
//VS_SPIRV-DAG: OpDecorate %entryPointParam_vsMain_m_arr_1_b Location 7

// The GLSL block pins the data flow as well as the layout: each declared
// leaf is captured by name and must receive a store from the matching
// struct field of the materialized return value.
//VS_GLSL: layout(location = 0)
//VS_GLSL: out float[[N0A:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 1)
//VS_GLSL: out float[[N0B:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 2)
//VS_GLSL: out float[[N1A:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 3)
//VS_GLSL: out float[[N1B:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 4)
//VS_GLSL: out float[[MA0A:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 5)
//VS_GLSL: out float[[MA0B:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 6)
//VS_GLSL: out float[[MA1A:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: layout(location = 7)
//VS_GLSL: out float[[MA1B:[ ]+[a-zA-Z0-9_]+]]
//VS_GLSL: [[N0A]] = {{.*}}n_0[0].a_0;
//VS_GLSL: [[N0B]] = {{.*}}n_0[0].b_0;
//VS_GLSL: [[N1A]] = {{.*}}n_0[1].a_0;
//VS_GLSL: [[N1B]] = {{.*}}n_0[1].b_0;
//VS_GLSL: [[MA0A]] = {{.*}}arr_0[0].a_0;
//VS_GLSL: [[MA0B]] = {{.*}}arr_0[0].b_0;
//VS_GLSL: [[MA1A]] = {{.*}}arr_0[1].a_0;
//VS_GLSL: [[MA1B]] = {{.*}}arr_0[1].b_0;

//TEST:SIMPLE(filecheck=OUT_SPIRV): -target spirv-asm -entry vsMainOut -stage vertex
//TEST:SIMPLE(filecheck=OUT_GLSL): -target glsl -entry vsMainOut -stage vertex
void vsMainOut(out VSOut o)
{
    o.pos = float4(0.0, 0.0, 0.0, 1.0);
    o.n[0] = Nested(1.0, 2.0);
    o.n[1] = Nested(3.0, 4.0);
    o.m.arr[0] = Nested(5.0, 6.0);
    o.m.arr[1] = Nested(7.0, 8.0);
}

//OUT_SPIRV-DAG: OpDecorate %o_n_0_a Location 0
//OUT_SPIRV-DAG: OpDecorate %o_n_0_b Location 1
//OUT_SPIRV-DAG: OpDecorate %o_n_1_a Location 2
//OUT_SPIRV-DAG: OpDecorate %o_n_1_b Location 3
//OUT_SPIRV-DAG: OpDecorate %o_m_arr_0_a Location 4
//OUT_SPIRV-DAG: OpDecorate %o_m_arr_0_b Location 5
//OUT_SPIRV-DAG: OpDecorate %o_m_arr_1_a Location 6
//OUT_SPIRV-DAG: OpDecorate %o_m_arr_1_b Location 7

//OUT_GLSL: layout(location = 0)
//OUT_GLSL: out float[[FOUT0A:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 1)
//OUT_GLSL: out float[[FOUT0B:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 2)
//OUT_GLSL: out float[[FOUT1A:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 3)
//OUT_GLSL: out float[[FOUT1B:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 4)
//OUT_GLSL: out float[[FOUTA0A:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 5)
//OUT_GLSL: out float[[FOUTA0B:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 6)
//OUT_GLSL: out float[[FOUTA1A:[ ]+[a-zA-Z0-9_]+]]
//OUT_GLSL: layout(location = 7)
//OUT_GLSL: out float[[FOUTA1B:[ ]+[a-zA-Z0-9_]+]]

struct FSIn
{
    float4 pos : SV_Position;
    Nested n[2];
}

//TEST:SIMPLE(filecheck=FS_SPIRV): -target spirv-asm -entry fsMain -stage fragment
//TEST:SIMPLE(filecheck=FS_GLSL): -target glsl -entry fsMain -stage fragment
float4 fsMain(FSIn i) : SV_Target
{
    uint j = uint(i.pos.x) & 1;
    return float4(i.n[0].a + i.n[1].b + i.n[j].a, 0.0, 0.0, 1.0);
}

//FS_SPIRV-DAG: OpDecorate %i_n_0_a Location 0
//FS_SPIRV-DAG: OpDecorate %i_n_0_b Location 1
//FS_SPIRV-DAG: OpDecorate %i_n_1_a Location 2
//FS_SPIRV-DAG: OpDecorate %i_n_1_b Location 3
// The runtime index j cannot select between separate variables, so the
// unrolled leaves are materialized into a function-local array and the
// index applies to that.
//FS_SPIRV: OpVariable %_ptr_Function__arr_Nested_int_2 Function
//FS_SPIRV: OpAccessChain %_ptr_Function_Nested %{{.*}} %j

//FS_GLSL: layout(location = 0)
//FS_GLSL: in float[[IN0A:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 1)
//FS_GLSL: in float[[IN0B:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 2)
//FS_GLSL: in float[[IN1A:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 3)
//FS_GLSL: in float[[IN1B:[ ]+[a-zA-Z0-9_]+]]

// A hull control-point output carries the same user array *and* the
// per-control-point dimension. The per-control-point dimension costs no
// Locations, so the unrolled elements still occupy 0..3 while every leaf
// stays a `float[3]` arrayed over control points.
//TEST:SIMPLE(filecheck=HS_SPIRV): -target spirv-asm -entry hsMain -stage hull
struct PatchConst
{
    float tess[3] : SV_TessFactor;
}

[domain("tri")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("patchConst")]
VSOut hsMain(uint id : SV_OutputControlPointID)
{
    VSOut o;
    o.pos = float4(float(id), 0.0, 0.0, 1.0);
    o.n[0] = Nested(1.0, 2.0);
    o.n[1] = Nested(3.0, 4.0);
    o.m.arr[0] = Nested(5.0, 6.0);
    o.m.arr[1] = Nested(7.0, 8.0);
    return o;
}

PatchConst patchConst()
{
    PatchConst p;
    p.tess[0] = 1.0;
    p.tess[1] = 1.0;
    p.tess[2] = 1.0;
    return p;
}

//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_n_0_a Location 0
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_n_0_b Location 1
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_n_1_a Location 2
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_n_1_b Location 3
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_m_arr_0_a Location 4
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_m_arr_0_b Location 5
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_m_arr_1_a Location 6
//HS_SPIRV-DAG: OpDecorate %entryPointParam_hsMain_m_arr_1_b Location 7
//HS_SPIRV: %entryPointParam_hsMain_n_0_a = OpVariable %_ptr_Output__arr_float_int_3 Output
//HS_SPIRV: %entryPointParam_hsMain_n_1_b = OpVariable %_ptr_Output__arr_float_int_3 Output
//HS_SPIRV: %entryPointParam_hsMain_m_arr_0_a = OpVariable %_ptr_Output__arr_float_int_3 Output

// A geometry input's outermost dimension counts vertices per primitive and
// costs no Locations: it must stay one arrayed variable while the user
// array nested inside unrolls element-major. Vertex count 3 differs from
// the user array length 2.
//TEST:SIMPLE(filecheck=GS_SPIRV): -target spirv-asm -entry gsMain -stage geometry
struct GSIn
{
    float4 pos : SV_Position;
    Nested n[2];
}

[maxvertexcount(3)]
void gsMain(triangle GSIn input[3], uint vid : SV_PrimitiveID, inout TriangleStream<float4> stream)
{
    uint i = vid % 3;
    uint j = vid & 1;
    float r = input[i].n[0].a + input[0].n[j].b + input[i].n[j].a;
    for (int v = 0; v < 3; ++v)
    {
        stream.Append(float4(r + input[v].pos.x, 0.0, 0.0, 1.0));
    }
    stream.RestartStrip();
}

//GS_SPIRV-DAG: OpDecorate %input_n_0_a Location 0
//GS_SPIRV-DAG: OpDecorate %input_n_0_b Location 1
//GS_SPIRV-DAG: OpDecorate %input_n_1_a Location 2
//GS_SPIRV-DAG: OpDecorate %input_n_1_b Location 3
//GS_SPIRV-DAG: %input_n_0_a = OpVariable %_ptr_Input__arr_float_int_3 Input
//GS_SPIRV-DAG: %input_n_1_b = OpVariable %_ptr_Input__arr_float_int_3 Input

// When the enclosing per-vertex count equals the user array length, the
// two dimensions are the same hash-consed array type; the legalization
// must still apply the vertex index at the leaves and the user index to
// the materialized local, never the other way around.
//TEST:SIMPLE(filecheck=GS2_GLSL): -target glsl -entry gsMain2 -stage geometry
struct GSIn2
{
    float4 pos : SV_Position;
    Nested n[2];
}

[maxvertexcount(2)]
void gsMain2(line GSIn2 input[2], uint vid : SV_PrimitiveID, inout TriangleStream<float4> stream)
{
    uint i = vid & 1;
    uint j = 1 - i;
    float r = input[i].n[j].a + input[j].n[i].b;
    for (int v = 0; v < 2; ++v)
    {
        stream.Append(float4(r + input[v].pos.x, 0.0, 0.0, 1.0));
        stream.Append(float4(r, 0.0, 0.0, 1.0));
        stream.Append(float4(0.0, r, 0.0, 1.0));
    }
    stream.RestartStrip();
}

//GS2_GLSL: in float  input_n_0_a_0[2];
//GS2_GLSL: in float  input_n_1_b_0[2];
// The vertex index i subscripts the unrolled leaf arrays directly...
//GS2_GLSL: Nested_0(input_n_0_a_0[i_0], input_n_0_b_0[i_0])
//GS2_GLSL: Nested_0(input_n_1_a_0[i_0], input_n_1_b_0[i_0])
// ...while the user index j applies to the materialized local afterwards.
//GS2_GLSL: _S3[j_0].a_0

// A domain patch-constant parameter is per-patch data that costs
// Locations, so its user arrays unroll like anywhere else; the control
// points read through OutputPatch stay arrayed per vertex.
//TEST:SIMPLE(filecheck=DS_SPIRV): -target spirv-asm -entry dsMain -stage domain
struct PatchData
{
    Nested cn[2];
}

[domain("tri")]
float4 dsMain(PatchConst pc, const OutputPatch<VSOut, 3> patch, PatchData d, float3 bary : SV_DomainLocation) : SV_Position
{
    uint i = uint(bary.x * 2.0) % 3;
    float r = patch[i].n[1].b + d.cn[0].a + d.cn[0].b + d.cn[1].a + d.cn[1].b;
    return float4(r, bary.y, bary.z, 1.0);
}

//DS_SPIRV-DAG: OpDecorate %patch_n_0_a Location 0
//DS_SPIRV-DAG: OpDecorate %patch_n_1_b Location 3
//DS_SPIRV-DAG: OpDecorate %patch_m_arr_0_a Location 4
//DS_SPIRV-DAG: OpDecorate %patch_m_arr_1_b Location 7
//DS_SPIRV-DAG: OpDecorate %d_cn_0_a Location 8
//DS_SPIRV-DAG: OpDecorate %d_cn_0_b Location 9
//DS_SPIRV-DAG: OpDecorate %d_cn_1_a Location 10
//DS_SPIRV-DAG: OpDecorate %d_cn_1_b Location 11
// The patch's per-vertex dimension stays arrayed...
//DS_SPIRV-DAG: %patch_n_0_a = OpVariable %_ptr_Input__arr_float_int_3 Input
// ...and the whole patch is materialized for the runtime control-point
// read.
//DS_SPIRV: OpVariable %_ptr_Function__arr_VSOut_int_3 Function

// An `inout` entry parameter copies the unrolled input leaves into the
// local on entry and back out to the output leaves on return.
//TEST:SIMPLE(filecheck=INOUT_SPIRV): -target spirv-asm -entry vsInOut -stage vertex
struct VtxData
{
    Nested n[2];
    float4 col : COLOR;
}

void vsInOut(inout VtxData io)
{
    float t = io.n[1].b;
    io.n[0].a = t + 1.0;
    io.n[1].b = t + 2.0;
    io.col = float4(t, 0.0, 0.0, 1.0);
}

//INOUT_SPIRV-DAG: OpDecorate %io_n_0_a Location 0
//INOUT_SPIRV-DAG: OpDecorate %io_n_0_b Location 1
//INOUT_SPIRV-DAG: OpDecorate %io_n_1_a Location 2
//INOUT_SPIRV-DAG: OpDecorate %io_n_1_b Location 3
//INOUT_SPIRV-DAG: OpDecorate %io_n_0_a_0 Location 0
//INOUT_SPIRV-DAG: OpDecorate %io_n_0_b_0 Location 1
//INOUT_SPIRV-DAG: OpDecorate %io_n_1_a_0 Location 2
//INOUT_SPIRV-DAG: OpDecorate %io_n_1_b_0 Location 3

// The same entry pinned for data flow: the copy-in reads the input leaves
// into the local and the copy-out stores the local's fields to the output
// leaves.
//TEST:SIMPLE(filecheck=INOUT_GLSL): -target glsl -entry vsInOut -stage vertex
//INOUT_GLSL: {{.*}} = io_n_0_a_0;
//INOUT_GLSL: io_n_0_a_1 = {{.*}}
//INOUT_GLSL: io_n_1_a_1 = {{.*}}

// Arrays of arrays unroll recursively: nn[i][j].f sits at
// base + (i*3 + j)*elementSize + fieldOffset, with double-indexed names.
//TEST:SIMPLE(filecheck=NN_SPIRV): -target spirv-asm -entry vsMain2 -stage vertex
struct VSOut2
{
    float4 pos : SV_Position;
    Nested nn[2][3];
}

VSOut2 vsMain2()
{
    VSOut2 o;
    o.pos = float4(0.0, 0.0, 0.0, 1.0);
    for (int i = 0; i < 2; ++i)
        for (int j = 0; j < 3; ++j)
            o.nn[i][j] = Nested(float(i * 3 + j), float(i * 3 + j) + 0.5f);
    return o;
}

//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_0_0_a Location 0
//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_0_1_a Location 2
//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_0_2_b Location 5
//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_1_0_a Location 6
//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_1_1_b Location 9
//NN_SPIRV-DAG: OpDecorate %entryPointParam_vsMain2_nn_1_2_b Location 11

// A nested user array in a hull control-point output: the control-point
// subscript must pass through to the leaves of both user dimensions
// without disturbing the tuple's element bookkeeping.
//TEST:SIMPLE(filecheck=HS2_SPIRV): -target spirv-asm -entry hsMain2 -stage hull
struct HSOut2
{
    float4 pos : SV_Position;
    Nested nn[2][4];
}

struct PatchConst2
{
    float tess[3] : SV_TessFactor;
    Nested pn[2];
}

[domain("tri")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("patchConst2")]
HSOut2 hsMain2(uint id : SV_OutputControlPointID)
{
    HSOut2 o;
    o.pos = float4(float(id), 0.0, 0.0, 1.0);
    o.nn[1][2] = Nested(float(id), float(id) + 0.5f);
    return o;
}

PatchConst2 patchConst2()
{
    PatchConst2 p;
    p.tess[0] = 1.0;
    p.tess[1] = 1.0;
    p.tess[2] = 1.0;
    p.pn[0] = Nested(1.0, 2.0);
    p.pn[1] = Nested(3.0, 4.0);
    return p;
}

//HS2_SPIRV-DAG: OpDecorate %entryPointParam_hsMain2_nn_1_2_a Location 12
//HS2_SPIRV-DAG: OpDecorate %entryPointParam_hsMain2_nn_1_2_b Location 13
// The patch-constant function's own user array unrolls element-major too
// (Patch-decorated leaves in the per-patch interface).
//HS2_SPIRV-DAG: OpDecorate %entryPointParam_patchConst2_pn_0_a Location 16
//HS2_SPIRV-DAG: OpDecorate %entryPointParam_patchConst2_pn_0_a Patch
//HS2_SPIRV-DAG: OpDecorate %entryPointParam_patchConst2_pn_1_b Location 19
//HS2_SPIRV-DAG: OpDecorate %entryPointParam_patchConst2_pn_1_b Patch
//HS2_SPIRV: %entryPointParam_hsMain2_nn_1_2_a = OpVariable %_ptr_Output__arr_float_int_3 Output
// The per-control-point store must reach the nn_1_2 leaves through the
// control-point index, not a dead local.
//HS2_SPIRV: OpAccessChain %_ptr_Output_float %entryPointParam_hsMain2_nn_1_2_a %{{.*}}
//HS2_SPIRV: OpAccessChain %_ptr_Output_float %entryPointParam_hsMain2_nn_1_2_b %{{.*}}

// A geometry stream output carrying a user array: `Append` writes the
// whole struct through a distinct route (the stream-output recursion plus
// the append rewrite), and the stores must reach the unrolled leaves.
//TEST:SIMPLE(filecheck=GSS_SPIRV): -target spirv-asm -entry gsStream -stage geometry
struct GSInS
{
    float4 pos : SV_Position;
}

[maxvertexcount(3)]
void gsStream(point GSInS input[1], inout TriangleStream<VSOut> stream)
{
    VSOut o;
    o.pos = float4(0.0, 0.0, 0.0, 1.0);
    o.n[0] = Nested(1.0, 2.0);
    o.n[1] = Nested(3.0, 4.0);
    o.m.arr[0] = Nested(5.0, 6.0);
    o.m.arr[1] = Nested(7.0, 8.0);
    stream.Append(o);
    stream.Append(o);
    stream.Append(o);
    stream.RestartStrip();
}

//GSS_SPIRV-DAG: OpDecorate %stream_n_0_a Location 0
//GSS_SPIRV-DAG: OpDecorate %stream_n_1_b Location 3
//GSS_SPIRV-DAG: OpDecorate %stream_m_arr_0_a Location 4
//GSS_SPIRV-DAG: OpDecorate %stream_m_arr_1_b Location 7
//GSS_SPIRV: OpStore %stream_n_0_a %{{.*}}
//GSS_SPIRV: OpStore %stream_n_1_b %{{.*}}

// A per-vertex input whose element type is *directly* an array of
// aggregates (no struct in between): the declared type orders vertices
// outermost while the unrolled tuple orders user elements outermost, so
// the first index must pass through to the leaves and only the second
// selects a user element.
//TEST:SIMPLE(filecheck=GSBARE_SPIRV): -target spirv-asm -entry gsBare -stage geometry
//TEST:SIMPLE(filecheck=GSBARE_GLSL): -target glsl -entry gsBare -stage geometry
typedef Nested NestedArr[2];

[maxvertexcount(3)]
void gsBare(triangle NestedArr input[3], uint vid : SV_PrimitiveID, inout TriangleStream<float4> stream)
{
    uint i = vid % 3;
    uint j = vid & 1;
    float r = input[i][j].a + input[0][1].b;
    for (int v = 0; v < 3; ++v)
        stream.Append(float4(r + float(v), 0.0, 0.0, 1.0));
    stream.RestartStrip();
}

//GSBARE_SPIRV-DAG: OpDecorate %input_0_a Location 0
//GSBARE_SPIRV-DAG: OpDecorate %input_0_b Location 1
//GSBARE_SPIRV-DAG: OpDecorate %input_1_a Location 2
//GSBARE_SPIRV-DAG: OpDecorate %input_1_b Location 3
// The vertex index i subscripts the per-vertex leaf arrays directly...
//GSBARE_GLSL: Nested_0(input_0_a_0[i_0], input_0_b_0[i_0])
//GSBARE_GLSL: Nested_0(input_1_a_0[i_0], input_1_b_0[i_0])
// ...the user index j applies to the materialized local afterwards...
//GSBARE_GLSL: _S3[uint(gl_PrimitiveIDIn) & 1U].a_0
// ...and the constant input[0][1] reads user element 1 of vertex 0.
//GSBARE_GLSL: input_1_b_0[0]

// The same shape as a hull patch input: materializing the whole patch
// must assemble the declared vertex-major order even though the tuple is
// user-element-major.
//TEST:SIMPLE(filecheck=HSBARE_SPIRV): -target spirv-asm -entry hsBareInput -stage hull
struct HSOut3
{
    float4 pos : SV_Position;
}

[domain("tri")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("patchConst")]
HSOut3 hsBareInput(InputPatch<NestedArr, 3> patch, uint id : SV_OutputControlPointID)
{
    HSOut3 o;
    uint i = id % 3;
    uint j = id & 1;
    o.pos = float4(patch[i][j].a + patch[0][1].b, 0.0, 0.0, 1.0);
    return o;
}

//HSBARE_SPIRV-DAG: OpDecorate %patch_0_a Location 0
//HSBARE_SPIRV-DAG: OpDecorate %patch_0_b Location 1
//HSBARE_SPIRV-DAG: OpDecorate %patch_1_a Location 2
//HSBARE_SPIRV-DAG: OpDecorate %patch_1_b Location 3
// The whole-patch materialization produces the declared [vertex][user]
// ordering: the function-local has type Nested[3][2]...
//HSBARE_SPIRV: OpVariable %_ptr_Function__arr__arr_Nested_int_2_int_3 Function
// ...the vertex index addresses its outer dimension...
//HSBARE_SPIRV: OpAccessChain %_ptr_Function__arr_Nested_int_2 %{{.*}} %i
// ...and the user index addresses the slab.
//HSBARE_SPIRV: OpAccessChain %_ptr_Function_Nested %{{.*}} %j

// A struct array whose elements carry an arrayed system value
// (SV_ClipDistance): the unroll would alias every element onto slot 0 of
// the shared builtin, so such arrays keep the single builtin global and
// the per-field layout (a single user field cannot overlap).
//TEST:SIMPLE(filecheck=CLIP_SPIRV): -target spirv-asm -entry fsClip -stage fragment
struct ClipElem
{
    float clip : SV_ClipDistance;
    float a;
}

struct FSInC
{
    ClipElem v[2];
}

float4 fsClip(FSInC i) : SV_Target
{
    return float4(i.v[0].clip + i.v[1].clip + i.v[0].a + i.v[1].a, 0.0, 0.0, 1.0);
}

// The user field stays one arrayed variable at Location 0, and the clip
// leaves share one builtin global of the full length, indexed per element.
//CLIP_SPIRV: OpDecorate %i_v_a Location 0
//CLIP_SPIRV: %gl_ClipDistance = OpVariable %_ptr_Input__arr_float_int_2 Input
//CLIP_SPIRV: %i_v_a = OpVariable %_ptr_Input__arr_float_int_2 Input
//CLIP_SPIRV: OpAccessChain %_ptr_Input_float %gl_ClipDistance %int_0
//CLIP_SPIRV: OpAccessChain %_ptr_Input_float %gl_ClipDistance %int_1

// A single-field struct still unrolls one varying per element (the split
// criterion is "the element type splits at all").
//TEST:SIMPLE(filecheck=S1_SPIRV): -target spirv-asm -entry vsSingle -stage vertex
struct Single
{
    float x;
}

struct VSOutS
{
    float4 pos : SV_Position;
    Single s[3];
}

VSOutS vsSingle()
{
    VSOutS o;
    o.pos = float4(0.0, 0.0, 0.0, 1.0);
    o.s[0] = Single(1.0);
    o.s[1] = Single(2.0);
    o.s[2] = Single(3.0);
    return o;
}

//S1_SPIRV-DAG: OpDecorate %entryPointParam_vsSingle_s_0_x Location 0
//S1_SPIRV-DAG: OpDecorate %entryPointParam_vsSingle_s_1_x Location 1
//S1_SPIRV-DAG: OpDecorate %entryPointParam_vsSingle_s_2_x Location 2

// A mesh output whose element type is directly an array of aggregates:
// declaring it without writing any element must compile (the per-element
// legalization loop is not applicable to element-array tuples). The unused
// leaves are dead-code eliminated, so this pins the surviving entry point.
//TEST:SIMPLE(filecheck=MESH_SPIRV): -target spirv-asm -entry meshBare -stage mesh
[outputtopology("triangle")]
[numthreads(3, 1, 1)]
void meshBare(out OutputVertices<NestedArr, 3> verts, out OutputIndices<uint3, 1> tris)
{
    SetMeshOutputCounts(3, 1);
}

//MESH_SPIRV: OpEntryPoint MeshEXT %meshBare "main"
//MESH_SPIRV: OpExecutionMode %meshBare OutputVertices 3

// Constant-indexed writes into a mesh output of array-typedef element type
// reach the unrolled leaves through the vertex index. (Runtime-indexed
// writes into such an output fail loudly with E99997 for now — a write
// across separately-declared leaf globals needs a per-index select chain,
// which is follow-up work on the mesh path.)
//TEST:SIMPLE(filecheck=MESHWRITE_SPIRV): -target spirv-asm -entry meshConstWrite -stage mesh
[outputtopology("triangle")]
[numthreads(3, 1, 1)]
void meshConstWrite(uint tig : SV_GroupIndex, out OutputVertices<NestedArr, 3> verts, out OutputIndices<uint3, 1> tris)
{
    SetMeshOutputCounts(3, 1);
    if (tig < 3)
    {
        verts[tig][0].a = 1.0f;
        verts[tig][1].b = 2.0f;
    }
    if (tig < 1)
        tris[tig] = uint3(0, 1, 2);
}

//MESHWRITE_SPIRV-DAG: OpDecorate %verts_0_a Location 0
//MESHWRITE_SPIRV-DAG: OpDecorate %verts_1_b Location 3
//MESHWRITE_SPIRV-DAG: %verts_0_a = OpVariable %_ptr_Output__arr_float_uint_3 Output
//MESHWRITE_SPIRV-DAG: %verts_1_b = OpVariable %_ptr_Output__arr_float_uint_3 Output
//MESHWRITE_SPIRV: OpAccessChain %_ptr_Output_float %verts_0_a %{{.*}}
//MESHWRITE_SPIRV: OpAccessChain %_ptr_Output_float %verts_1_b %{{.*}}

// A bare per-vertex input whose vertex count equals the user array length:
// the declared type Nested[2][2] is the same hash-consed IRType* as the
// tuple's user-outer type, so only the explicit enclosing-dimension state —
// never a type comparison — can route the two indices correctly.
//TEST:SIMPLE(filecheck=GSBARE2_GLSL): -target glsl -entry gsBare2 -stage geometry
[maxvertexcount(2)]
void gsBare2(line NestedArr input[2], uint vid : SV_PrimitiveID, inout TriangleStream<float4> stream)
{
    uint i = vid & 1;
    uint j = 1 - i;
    float r = input[i][j].a + input[0][1].b;
    for (int v = 0; v < 2; ++v)
    {
        stream.Append(float4(r + float(v), 0.0, 0.0, 1.0));
        stream.Append(float4(r, 0.0, 0.0, 1.0));
        stream.Append(float4(0.0, r, 0.0, 1.0));
    }
    stream.RestartStrip();
}

//GSBARE2_GLSL: in float  input_0_a_0[2];
//GSBARE2_GLSL: Nested_0(input_0_a_0[i_0], input_0_b_0[i_0])
//GSBARE2_GLSL: Nested_0(input_1_a_0[i_0], input_1_b_0[i_0])
//GSBARE2_GLSL: _S3[1U - i_0].a_0
//GSBARE2_GLSL: input_1_b_0[0]

// A bare patch input of a nested array typedef: the whole-patch
// materialization must use the recorded patch size — not the inner user
// count — when assembling the vertex-major local.
//TEST:SIMPLE(filecheck=HSBARE2_SPIRV): -target spirv-asm -entry hsNestedPatch -stage hull
typedef Nested NN[2][4];

[domain("tri")]
[partitioning("fractional_odd")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(3)]
[patchconstantfunc("patchConst")]
HSOut3 hsNestedPatch(InputPatch<NN, 3> patch, uint id : SV_OutputControlPointID)
{
    HSOut3 o;
    uint i = id % 3;
    o.pos = float4(patch[i][1][2].a + patch[0][0][3].b, 0.0, 0.0, 1.0);
    return o;
}

//HSBARE2_SPIRV-DAG: OpDecorate %patch_0_0_a Location 0
//HSBARE2_SPIRV-DAG: OpDecorate %patch_1_3_b Location 15
// The materialized local is vertex-major: [patch size 3][outer 2][inner 4].
//HSBARE2_SPIRV: OpVariable %_ptr_Function__arr__arr__arr_Nested_int_4_int_2_int_3 Function
// The vertex index addresses the outer dimension.
//HSBARE2_SPIRV: OpAccessChain %_ptr_Function__arr__arr_Nested_int_4_int_2 %{{.*}} %i

// An aggregate whose fields are all system-value consumes no varying
// Locations; its array keeps a single arrayed variable (zero-Location
// elements cannot overlap). This entry pins only that creation no longer
// aborts the compile; the unused arrayed variable is dead-code eliminated
// before emission, so no layout line is pinned.
//TEST:SIMPLE(filecheck=SYSV_SPIRV): -target spirv-asm -entry fsSys -stage fragment
struct PerVtx
{
    float4 pos : SV_Position;
}

struct FSSysIn
{
    PerVtx p[2];
    float4 col : COLOR;
}

float4 fsSys(FSSysIn i) : SV_Target { return i.col; }

//SYSV_SPIRV: OpDecorate %i_col Location 0
