// Metal codegen for multisample GetDimensions and depth-texture Gather (issues #12588, #12589).
// Each case uses its own entry point so a single slang-test invocation emits exactly one texture's
// call, keeping every positive/negative check bound to that one receiver — a regression in one
// variant cannot be masked by the other's correct output.
//
// Every METAL text-check leg has a *LIB twin running the same entry point through `-target
// metallib`, which invokes the Apple Metal compiler where a toolchain exists (macOS CI) and is
// automatically ignored elsewhere. The LIB legs are the compile-acceptance check: both bugs
// pinned here were Metal toolchain rejections of previously emitted text, so text matching
// alone cannot prove the fix.

// Multisample GetDimensions: get_width()/get_height() take no LOD argument. Applies to
// depth, color, and array multisample textures.
//TEST:SIMPLE(filecheck=DEPTHDIMS): -stage compute -entry depthDimsMain -target metal
//TEST:SIMPLE(filecheck=DEPTHDIMSLIB): -stage compute -entry depthDimsMain -target metallib
//TEST:SIMPLE(filecheck=COLORDIMS): -stage compute -entry colorDimsMain -target metal
//TEST:SIMPLE(filecheck=COLORDIMSLIB): -stage compute -entry colorDimsMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHDIMSARR): -stage compute -entry depthDimsArrayMain -target metal
//TEST:SIMPLE(filecheck=DEPTHDIMSARRLIB): -stage compute -entry depthDimsArrayMain -target metallib
//TEST:SIMPLE(filecheck=COLORDIMSARR): -stage compute -entry colorDimsArrayMain -target metal
//TEST:SIMPLE(filecheck=COLORDIMSARRLIB): -stage compute -entry colorDimsArrayMain -target metallib

// Gather: Metal depth-texture `gather` takes no component argument, but color
// `texture2d::gather` does. Each depth shape (2D, 2D-array, cube, cube-array) must omit
// `metal::component(...)`; the color control must keep it.
//TEST:SIMPLE(filecheck=DEPTHGATHER): -stage compute -entry depthGatherMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHERLIB): -stage compute -entry depthGatherMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHGATHERARR): -stage compute -entry depthGatherArrayMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHERARRLIB): -stage compute -entry depthGatherArrayMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHGATHERCUBE): -stage compute -entry depthGatherCubeMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHERCUBELIB): -stage compute -entry depthGatherCubeMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHGATHERCUBEARR): -stage compute -entry depthGatherCubeArrayMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHERCUBEARRLIB): -stage compute -entry depthGatherCubeArrayMain -target metallib
//TEST:SIMPLE(filecheck=COLORGATHER): -stage compute -entry colorGatherMain -target metal
//TEST:SIMPLE(filecheck=COLORGATHERLIB): -stage compute -entry colorGatherMain -target metallib

// The component-named Gather variants (GatherRed/Green/Blue/Alpha) route through the same
// intrinsic, and the 4-offset Gather form emulates through the offset intrinsic; both share the
// depth/color component rule.
//TEST:SIMPLE(filecheck=DEPTHGATHERRED): -stage compute -entry depthGatherRedMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHERREDLIB): -stage compute -entry depthGatherRedMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHGATHER4OFF): -stage compute -entry depthGather4OffsetMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHER4OFFLIB): -stage compute -entry depthGather4OffsetMain -target metallib

// The offset variant of Gather shares the same depth/color component rule; Metal supports it
// only for 2D textures.
//TEST:SIMPLE(filecheck=DEPTHGATHEROFF): -stage compute -entry depthGatherOffsetMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHEROFFLIB): -stage compute -entry depthGatherOffsetMain -target metallib
//TEST:SIMPLE(filecheck=DEPTHGATHEROFFARR): -stage compute -entry depthGatherOffsetArrayMain -target metal
//TEST:SIMPLE(filecheck=DEPTHGATHEROFFARRLIB): -stage compute -entry depthGatherOffsetArrayMain -target metallib
//TEST:SIMPLE(filecheck=COLORGATHEROFF): -stage compute -entry colorGatherOffsetMain -target metal
//TEST:SIMPLE(filecheck=COLORGATHEROFFLIB): -stage compute -entry colorGatherOffsetMain -target metallib

DepthTexture2DMS depthMS;
Texture2DMS<float4> colorMS;
DepthTexture2DMSArray depthMSArray;
Texture2DMSArray<float4> colorMSArray;
DepthTexture2D depthTex;
DepthTexture2DArray depthArray;
DepthTextureCube depthCube;
DepthTextureCubeArray depthCubeArray;
Texture2D<float4> colorTex;
SamplerState samp;
RWStructuredBuffer<float> outBuf;

[numthreads(1, 1, 1)]
void depthDimsMain()
{
    uint w, h, s;
    depthMS.GetDimensions(w, h, s);
    // DEPTHDIMS: get_width()
    // DEPTHDIMS: get_height()
    // DEPTHDIMS-NOT: get_width(0)
    // DEPTHDIMS-NOT: get_height(0)
    // DEPTHDIMSLIB: @depthDimsMain
    // DEPTHDIMSLIB-NOT: error :
    outBuf[0] = float(w + h + s);
}

[numthreads(1, 1, 1)]
void colorDimsMain()
{
    uint w, h, s;
    colorMS.GetDimensions(w, h, s);
    // COLORDIMS: get_width()
    // COLORDIMS: get_height()
    // COLORDIMS-NOT: get_width(0)
    // COLORDIMS-NOT: get_height(0)
    // COLORDIMSLIB: @colorDimsMain
    // COLORDIMSLIB-NOT: error :
    outBuf[0] = float(w + h + s);
}

[numthreads(1, 1, 1)]
void depthDimsArrayMain()
{
    uint w, h, e, s;
    depthMSArray.GetDimensions(w, h, e, s);
    // DEPTHDIMSARR: get_width()
    // DEPTHDIMSARR: get_height()
    // DEPTHDIMSARR: get_array_size()
    // DEPTHDIMSARR-NOT: get_width(0)
    // DEPTHDIMSARR-NOT: get_height(0)
    // DEPTHDIMSARRLIB: @depthDimsArrayMain
    // DEPTHDIMSARRLIB-NOT: error :
    outBuf[0] = float(w + h + e + s);
}

[numthreads(1, 1, 1)]
void colorDimsArrayMain()
{
    uint w, h, e, s;
    colorMSArray.GetDimensions(w, h, e, s);
    // COLORDIMSARR: get_width()
    // COLORDIMSARR: get_height()
    // COLORDIMSARR: get_array_size()
    // COLORDIMSARR-NOT: get_width(0)
    // COLORDIMSARR-NOT: get_height(0)
    // COLORDIMSARRLIB: @colorDimsArrayMain
    // COLORDIMSARRLIB-NOT: error :
    outBuf[0] = float(w + h + e + s);
}

[numthreads(1, 1, 1)]
void depthGatherMain()
{
    // DEPTHGATHER: gather(
    // DEPTHGATHER-NOT: metal::component
    // DEPTHGATHERLIB: @depthGatherMain
    // DEPTHGATHERLIB-NOT: error :
    outBuf[0] = depthTex.Gather(samp, float2(0.5, 0.5)).x;
}

[numthreads(1, 1, 1)]
void depthGatherArrayMain()
{
    // DEPTHGATHERARR: gather(
    // DEPTHGATHERARR-NOT: metal::component
    // DEPTHGATHERARRLIB: @depthGatherArrayMain
    // DEPTHGATHERARRLIB-NOT: error :
    outBuf[0] = depthArray.Gather(samp, float3(0.5, 0.5, 0)).x;
}

[numthreads(1, 1, 1)]
void depthGatherCubeMain()
{
    // DEPTHGATHERCUBE: gather(
    // DEPTHGATHERCUBE-NOT: metal::component
    // DEPTHGATHERCUBELIB: @depthGatherCubeMain
    // DEPTHGATHERCUBELIB-NOT: error :
    outBuf[0] = depthCube.Gather(samp, float3(0.5, 0.5, 0.5)).x;
}

[numthreads(1, 1, 1)]
void depthGatherCubeArrayMain()
{
    // DEPTHGATHERCUBEARR: gather(
    // DEPTHGATHERCUBEARR-NOT: metal::component
    // DEPTHGATHERCUBEARRLIB: @depthGatherCubeArrayMain
    // DEPTHGATHERCUBEARRLIB-NOT: error :
    outBuf[0] = depthCubeArray.Gather(samp, float4(0.5, 0.5, 0.5, 0)).x;
}

[numthreads(1, 1, 1)]
void colorGatherMain()
{
    // COLORGATHER: gather({{.*}}metal::component(
    // COLORGATHERLIB: @colorGatherMain
    // COLORGATHERLIB-NOT: error :
    outBuf[0] = colorTex.Gather(samp, float2(0.5, 0.5)).x;
}

[numthreads(1, 1, 1)]
void depthGatherRedMain()
{
    // DEPTHGATHERRED: gather(
    // DEPTHGATHERRED-NOT: metal::component
    // DEPTHGATHERREDLIB: @depthGatherRedMain
    // DEPTHGATHERREDLIB-NOT: error :
    outBuf[0] = depthTex.GatherRed(samp, float2(0.5, 0.5)).x;
}

[numthreads(1, 1, 1)]
void depthGather4OffsetMain()
{
    // DEPTHGATHER4OFF: gather(
    // DEPTHGATHER4OFF-NOT: metal::component
    // DEPTHGATHER4OFFLIB: @depthGather4OffsetMain
    // DEPTHGATHER4OFFLIB-NOT: error :
    outBuf[0] = depthTex.Gather(samp, float2(0.5, 0.5), int2(1, 1), int2(0, 1), int2(1, 0), int2(2, 2)).x;
}

[numthreads(1, 1, 1)]
void depthGatherOffsetMain()
{
    // DEPTHGATHEROFF: gather(
    // DEPTHGATHEROFF-NOT: metal::component
    // DEPTHGATHEROFFLIB: @depthGatherOffsetMain
    // DEPTHGATHEROFFLIB-NOT: error :
    outBuf[0] = depthTex.Gather(samp, float2(0.5, 0.5), int2(1, 1)).x;
}

[numthreads(1, 1, 1)]
void depthGatherOffsetArrayMain()
{
    // DEPTHGATHEROFFARR: gather(
    // DEPTHGATHEROFFARR-NOT: metal::component
    // DEPTHGATHEROFFARRLIB: @depthGatherOffsetArrayMain
    // DEPTHGATHEROFFARRLIB-NOT: error :
    outBuf[0] = depthArray.Gather(samp, float3(0.5, 0.5, 0), int2(1, 1)).x;
}

[numthreads(1, 1, 1)]
void colorGatherOffsetMain()
{
    // COLORGATHEROFF: gather({{.*}}metal::component(
    // COLORGATHEROFFLIB: @colorGatherOffsetMain
    // COLORGATHEROFFLIB-NOT: error :
    outBuf[0] = colorTex.Gather(samp, float2(0.5, 0.5), int2(1, 1)).x;
}
