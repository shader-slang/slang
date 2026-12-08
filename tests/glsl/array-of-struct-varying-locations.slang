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
// This covers a vertex output (struct return, nested struct array, and an
// `out` parameter entry), a fragment input with a runtime index, geometry
// inputs where the per-vertex dimension must stay arrayed (including the
// case where its length equals the user array's), a domain patch-constant
// struct (which costs Locations and must unroll), an `inout` entry, nested
// arrays, and a hull control-point output.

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

// An aggregate whose fields are all system-value consumes no varying
// Locations; its array keeps a single arrayed variable (zero-Location
// elements cannot overlap) and its creation must not abort the compile.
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
