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
// `out` parameter entry) and a fragment input with a runtime index.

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

//VS_SPIRV: OpDecorate %entryPointParam_main_n_0_a Location 0
//VS_SPIRV: OpDecorate %entryPointParam_main_n_0_b Location 1
//VS_SPIRV: OpDecorate %entryPointParam_main_n_1_a Location 2
//VS_SPIRV: OpDecorate %entryPointParam_main_n_1_b Location 3
//VS_SPIRV: OpDecorate %entryPointParam_main_m_arr_0_a Location 4
//VS_SPIRV: OpDecorate %entryPointParam_main_m_arr_0_b Location 5
//VS_SPIRV: OpDecorate %entryPointParam_main_m_arr_1_a Location 6
//VS_SPIRV: OpDecorate %entryPointParam_main_m_arr_1_b Location 7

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

//OUT_SPIRV: OpDecorate %o_n_0_a Location 0
//OUT_SPIRV: OpDecorate %o_n_0_b Location 1
//OUT_SPIRV: OpDecorate %o_n_1_a Location 2
//OUT_SPIRV: OpDecorate %o_n_1_b Location 3
//OUT_SPIRV: OpDecorate %o_m_arr_0_a Location 4
//OUT_SPIRV: OpDecorate %o_m_arr_0_b Location 5
//OUT_SPIRV: OpDecorate %o_m_arr_1_a Location 6
//OUT_SPIRV: OpDecorate %o_m_arr_1_b Location 7

//OUT_GLSL: layout(location = 0)
//OUT_GLSL: out float[[FOUT0A:[ ]+[a-zA-Z0-9_]+]]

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

//FS_SPIRV: OpDecorate %i_n_0_a Location 0
//FS_SPIRV: OpDecorate %i_n_0_b Location 1
//FS_SPIRV: OpDecorate %i_n_1_a Location 2
//FS_SPIRV: OpDecorate %i_n_1_b Location 3

//FS_GLSL: layout(location = 0)
//FS_GLSL: in float[[IN0A:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 1)
//FS_GLSL: in float[[IN0B:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 2)
//FS_GLSL: in float[[IN1A:[ ]+[a-zA-Z0-9_]+]]
//FS_GLSL: layout(location = 3)
//FS_GLSL: in float[[IN1B:[ ]+[a-zA-Z0-9_]+]]
