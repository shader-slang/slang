//TEST:SIMPLE(filecheck=METAL): -stage compute -entry computeMain -target metal -DEMIT_SOURCE
//TEST:SIMPLE(filecheck=METALLIB): -stage compute -entry computeMain -target metallib -DEMIT_SOURCE

// The Metal functions `read` of the multisample textures take an unsigned coordinate. The Metal 4
// compiler does not convert a signed integer coordinate to an unsigned one implicitly.
// See https://github.com/shader-slang/slang/issues/8457 and
// https://github.com/shader-slang/slang/issues/12587

// METALLIB-NOT: error :
// METALLIB: @computeMain

Texture2DMS<float4> texMS;
Texture2DMSArray<float4> texMSArray;
DepthTexture2DMS depthTexMS;
DepthTexture2DMSArray depthTexMSArray;
RWTexture2D<float4> output;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int2 location = int2(tid.xy);
    int3 locationArray = int3(tid);
    uint sampleIndex = 0;

    // METAL: {{.*}}access::read{{.*}}
    // METAL: .read(vec<uint,2>(
    float4 v = texMS.Load(location, sampleIndex);

    // METAL: .read(vec<uint,2>(
    v += texMSArray.Load(locationArray, sampleIndex);

    // METAL: .read(vec<uint,2>(
    v += depthTexMS.Load(location, sampleIndex);

    // METAL: .read(vec<uint,2>(
    v += depthTexMSArray.Load(locationArray, sampleIndex);

    output[location] = v;
}
