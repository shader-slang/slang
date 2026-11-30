//TEST:COMPARE_COMPUTE(targets=vk+glsl+cuda+cpu+llvm, filecheck-buffer=CHK):
//TODO: metal is currently failing even with emulation, investigate.
// No support for uint16_t on fxc - we need SM6.2 and dxil to use uint16_t with d3d12
// https://docs.microsoft.com/en-us/windows/win32/direct3dhlsl/hlsl-shader-model-6-0-features-for-direct3d-12
//TEST:COMPARE_COMPUTE(targets=dx12, filecheck-buffer=CHK):-profile cs_6_2 -render-feature hardware-device
// wgpu only has 32-bit support, so we do not try and test it here

//CHK:1

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<uint> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    uint r1 = countbits(uint16_t(0b1U) << 8);
    uint2 r2 = countbits(uint16_t2(uint16_t(0b0U) << 8, uint16_t(0b1U) << 8));
    uint3 r3 = countbits(uint16_t3(uint16_t(0b0U) << 8, uint16_t(0b1U) << 8, uint16_t(0b11U) << 8));
    uint4 r4 = countbits(uint16_t4(uint16_t(0b0U) << 8, uint16_t(0b1U) << 8, uint16_t(0b11U) << 8, uint16_t(0b111U) << 8));

    uint r5 = countbits(int16_t(0b1) << 8);
    uint2 r6 = countbits(int16_t2(int16_t(0b0) << 8, int16_t(0b1) << 8));
    uint3 r7 = countbits(int16_t3(int16_t(0b0) << 8, int16_t(0b1) << 8, int16_t(0b11) << 8));
    uint4 r8 = countbits(int16_t4(int16_t(0b0) << 8, int16_t(0b1) << 8, int16_t(0b11) << 8, int16_t(0b111) << 8));

    // A shift whose count is at least the operand width has a target-defined
    // value, so it cannot feed a portable runtime assertion. A zero operand
    // keeps the countbits-of-zero coverage without an oversized count.
    uint16_t shiftedZeroU16 = uint16_t(0) << 8;
    int16_t shiftedZeroI16 = int16_t(0) << 8;

    uint bitCountShiftedZeroU16 = countbits(shiftedZeroU16);
    uint bitCountShiftedZeroI16 = countbits(shiftedZeroI16);

    outputBuffer[0] = true
        && (r1 == 1)
        && (r2.x == 0 && r2.y == 1)
        && (r3.x == 0 && r3.y == 1 && r3.z == 2)
        && (r4.x == 0 && r4.y == 1 && r4.z == 2 && r4.w == 3)
        && (r5 == 1)
        && (r6.x == 0 && r6.y == 1)
        && (r7.x == 0 && r7.y == 1 && r7.z == 2)
        && (r8.x == 0 && r8.y == 1 && r8.z == 2 && r8.w == 3)
        && (bitCountShiftedZeroU16 == 0 && bitCountShiftedZeroI16 == 0)
        ;
}
