// gather-texture2darray.slang

//TEST:COMPARE_COMPUTE(targets=vk+cpu+llvm, filecheck-buffer=CHECK):-output-using-type -render-feature hardware-device
// `nvHLSLExtns.h` is not found. The test does not define `NV_SHADER_EXTN_SLOT`, so `slang-test` does not add the NVAPI include path for DXC.
//TEST:SIMPLE(filecheck=HLSL,no-downstream-validation):-target hlsl -profile cs_6_6 -entry computeMain
// TODO(#14153): Remove `no-downstream-validation` when #14153 is fixed.
// `RWTexture2D<float>.InterlockedAddF32` emits `texture2d<float>::atomic_fetch_add`, which MSL does not have.
//TEST:SIMPLE(filecheck=MTL,no-downstream-validation):-target metal -entry computeMain -stage compute

// Test atomics on a RWTexture2D<float>.

//TEST_INPUT: set t = RWTexture2D(format=R32Float, size=4, content = zero, mipMaps = 1)
[format("r32f")]
globallycoherent RWTexture2D<float> t;

//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name outputBuffer
RWStructuredBuffer<float> outputBuffer;

[shader("compute")]
[numthreads(4, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    float originalValue;

    // HLSL: {{.*}}originalValue{{.*}} = NvInterlockedAddFp32({{.*}}t{{.*}}, {{.*}}, {{.*}}1.0{{.*}});
    // MSL texture atomics exist for int and uint texels only, so Metal diagnoses this.
    // MTL: error[E55204]{{.*}}
    // MTL: intrinsic operation 'Unsupported floating point atomic operation' is not supported
    t.InterlockedAddF32(uint2(1, 0), 1.0, originalValue);

    AllMemoryBarrier();

    // CHECK: 4.0
    outputBuffer[0] = t[uint2(1, 0)] + originalValue;

}
