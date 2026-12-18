// A write to part of a texel of an `RWTexture` on CUDA is lowered to a non-atomic
// read-modify-write of the whole texel, silently (shader-slang/slang#12627).
// A write that replaces the whole texel needs no read, so it is not diagnosed. The CUDA
// prelude converts on read only for a matching format and element pair ('float' on 'r16f',
// 'float2' on 'rg16f', 'float4' on 'rgba16f'), and has no converting read for layered
// surfaces, so a write that reads the texel through any other conversion is rejected.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target cuda -entry computeMain -stage compute
//TEST:SIMPLE(diag=UNSUPPORTED): -target cuda -entry computeMain -stage compute -DUNSUPPORTED
// An eight-wide element type reaches the vector-width validator only after the
// image-subscript legalization pass has run; the FileCheck pins that the pass
// lowers it without crashing first.
//TEST:SIMPLE(filecheck=WIDE,exit-code=2): -target cuda -entry wideMain -stage compute -DWIDE

RWTexture2D<float4> gTex;
[format("rgba8")]
RWTexture2D<float4> gUnormTex;
[format("r16f")]
RWTexture2DArray<float> gHalfScalarArray;
[format("rg16f")]
RWTexture2D<float2> gHalfPair;
[format("rg16f")]
RWTexture2D<unorm float2> gHalfNormPair;
[format("rg16f")]
RWTexture2D<snorm float2> gHalfNormSnorm;

#ifdef UNSUPPORTED
[format("rgba16f")]
RWTexture2DArray<float4> gHalfArray;
[format("rg16f")]
RWTexture2D<float4> gHalfMismatch;
[format("rgba16f")]
RWTexture2D<float2> gHalfNarrow;
[format("rg16f")]
RWTexture2D<int2> gIntOnHalf;
[format("rg16f")]
RWTexture2D<unorm float4> gHalfNormQuad;
#endif

#ifdef WIDE
RWTexture2D<vector<float, 8>> gWideTex;
RWStructuredBuffer<uint> gIndex;
#endif

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    gTex[tid.xy].w = 1.0f;

    gTex[tid.xy].xy = float2(1.0f, 2.0f);

    // Writing the whole texel, directly or through a swizzle that assigns every component,
    // is a plain surface write. A converting write from `rgba8` exists, so it is accepted.
    gTex[tid.xy] = float4(1.0f, 2.0f, 3.0f, 4.0f);
    gTex[tid.xy].xyzw = float4(1.0f, 2.0f, 3.0f, 4.0f);
    gUnormTex[tid.xy].wzyx = float4(1.0f, 2.0f, 3.0f, 4.0f);

    // `.x` of a scalar texel writes the whole texel, and a layered surface has a converting
    // write.
    gHalfScalarArray[tid].x = 1.0f;

    // A matching element width takes the converting read, so it is accepted like the rest
    // of this run.
    gHalfPair[tid.xy].x = 1.0f;

    // A norm-attributed element is measured by the value type it wraps, so it takes the
    // converting read of the same width.
    gHalfNormPair[tid.xy].x = 1.0f;

    // A signed-norm element unwraps the same way.
    gHalfNormSnorm[tid.xy].x = 1.0f;

#ifdef UNSUPPORTED
    // There is no converting read from `rgba8`.
    gUnormTex[tid.xy].w = 1.0f;
//UNSUPPORTED:          ^ error E56117
//UNSUPPORTED:          ^ this write to a texel is lowered to a CUDA surface read that converts

    // A layered surface has no converting read.
    gHalfArray[tid].w = 1.0f;
//UNSUPPORTED:        ^ error E56117
//UNSUPPORTED:        ^ this write to a texel is lowered to a CUDA surface read that converts

    // A `float4` element reads a wider texel than `rg16f` stores.
    gHalfMismatch[tid.xy].w = 1.0f;
//UNSUPPORTED:              ^ error E56117
//UNSUPPORTED:              ^ this write to a texel is lowered to a CUDA surface read that converts

    // A `float2` element reads a narrower texel than `rgba16f` stores.
    gHalfNarrow[tid.xy].y = 1.0f;
//UNSUPPORTED:            ^ error E56117
//UNSUPPORTED:            ^ this write to a texel is lowered to a CUDA surface read that converts

    // An `int2` element has no converting read at all.
    gIntOnHalf[tid.xy].x = 1;
//UNSUPPORTED:           ^ error E56117
//UNSUPPORTED:           ^ this write to a texel is lowered to a CUDA surface read that converts

    // An attributed element is measured by its wrapped type, so a wrapped width that does
    // not match the format is still rejected.
    gHalfNormQuad[tid.xy].x = 1.0f;
//UNSUPPORTED:              ^ error E56117
//UNSUPPORTED:              ^ this write to a texel is lowered to a CUDA surface read that converts
#endif
}

#ifdef WIDE
[numthreads(1, 1, 1)]
void wideMain(uint3 tid : SV_DispatchThreadID)
{
    gWideTex[tid.xy][gIndex[0]] = 1.0f;
}
#endif
//WIDE: error[E38206]: invalid vector element count
