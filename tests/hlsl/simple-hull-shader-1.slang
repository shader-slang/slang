// TODO: Remove `no-downstream-validation` when FXC accepts the output. FXC: error X3503: 'hullMain': function return value missing semantics
//TEST:SIMPLE(filecheck=HLSL,no-downstream-validation):-target hlsl -entry hullMain -stage hull
// TODO(#15021): Remove `no-downstream-validation` when #15021 is fixed. The patch constant function returns a struct but ends with `return;`.
//TEST:SIMPLE(filecheck=GLSL,no-downstream-validation):-target glsl -entry hullMain -stage hull
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -entry hullMain -stage hull

//HLSL: hullMain

//GLSL-DAG: location = 0
//GLSL-DAG: location = 1
//GLSL-DAG: location = 2

//SPIRV-DAG: OpDecorate {{.*}} Location 0
//SPIRV-DAG: OpDecorate {{.*}} Location 1
//SPIRV-DAG: OpDecorate {{.*}} Location 2

struct HsOut
{
    float2 pos;
    float2 hm;
};

struct HscOut
{
    float EdgeTessFactor[4] : SV_TessFactor;
    float InsideTessFactor[2] : SV_InsideTessFactor;
    uint instanceId;
};

[domain("quad")]
[partitioning("integer")]
[outputtopology("triangle_ccw")]
[outputcontrolpoints(4)]
[patchconstantfunc("constants")]
HsOut hullMain()
{
    HsOut o;
    o.pos = 1;
    o.hm = 2;
    return o;
}

HscOut constants()
{
    HscOut o;
    o.instanceId = 123;
    o.EdgeTessFactor[0] = 1;
    o.EdgeTessFactor[1] = 2;
    o.EdgeTessFactor[2] = 3;
    o.EdgeTessFactor[3] = 4;
    o.InsideTessFactor[0] = 0.5;
    o.InsideTessFactor[1] = 0.5;
    return o;
}
