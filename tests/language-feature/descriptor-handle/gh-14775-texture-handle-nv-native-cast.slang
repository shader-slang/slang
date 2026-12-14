// The `uint64` `DescriptorHandle` constructor's representation cast moved into the
// `__castUInt64ToDescriptorHandle` intrinsic helper (shader-slang/slang#14775 / #14776). The
// diagnostic tests in this family check warnings only, so this compile-only test pins the
// emitted code for the encodable-kind path: with `spvBindlessTextureNV` enabled, a texture
// handle built from a `uint64` value must still lower to the native NV conversion
// (`OpConvertUToImageNV`) rather than silently miscompile through the refactored helper. The
// value is a nonzero constant and the emitted `OpConstant` is pinned too, so a truncated or
// dropped operand cannot pass an opcode-only check.

//TEST:SIMPLE(filecheck=CHECK): -target spirv-asm -profile spirv_1_6 -capability spvBindlessTextureNV -stage compute -entry computeMain

[[vk::binding(0)]] RWTexture1D<float> outputTexture;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    var handle = Texture2D<float>.Handle(uint64_t(0x1234567890));
    Texture2D<float> t = handle;
    //CHECK: %[[VAL:.*]] = OpConstant %ulong 78187493520
    //CHECK: OpConvertUToImageNV {{.*}}%[[VAL]]
    outputTexture[0] = t[int2(0, 0)];
}
