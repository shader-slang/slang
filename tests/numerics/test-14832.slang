// 8- and 16-bit integer arithmetic computes in the operand type, so results wrap at the
// operand width like SPIR-V/HLSL do, not at the `int` width that C++ integer promotion
// would give on the CPU and CUDA targets (#14832).

//TEST(compute):COMPARE_COMPUTE(targets=cpu+cuda, filecheck-buffer=CHECK):-output-using-type
//TEST(compute):COMPARE_COMPUTE(targets=vk, filecheck-buffer=CHECK):-render-feature int16 -output-using-type
//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // Reading the buffer keeps the values from being folded at compile time.
    uint8_t a = uint8_t(255 + outputBuffer[0]);
    int8_t b = int8_t(127 + outputBuffer[0]);
    uint8_t z = uint8_t(outputBuffer[0]);
    uint16_t u = uint16_t(65535 + outputBuffer[0]);
    int16_t s = int16_t(32767 + outputBuffer[0]);

    outputBuffer[0] = (a + uint8_t(1) == uint8_t(0)) ? 1 : 0; // expected 1
    outputBuffer[1] = int(a * uint8_t(2));                    // expected 254
    outputBuffer[2] = int(b + int8_t(1));                     // expected -128
    outputBuffer[3] = int(~a);                                // expected 0
    outputBuffer[4] = int(z - uint8_t(1));                    // expected 255
    outputBuffer[5] = int(-a);                                   // expected 1
    outputBuffer[6] = int(a << uint(1));                       // expected 254
    outputBuffer[7] = int(u + uint16_t(1));                    // expected 0
    outputBuffer[8] = int(s + int16_t(1));                     // expected -32768
}
// CHECK: 1
// CHECK-NEXT: 254
// CHECK-NEXT: -128
// CHECK-NEXT: 0
// CHECK-NEXT: 255
// CHECK-NEXT: 1
// CHECK-NEXT: 254
// CHECK-NEXT: 0
// CHECK-NEXT: -32768
