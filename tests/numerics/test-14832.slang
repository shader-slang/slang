// 8- and 16-bit integer arithmetic computes in the operand type, so results wrap at the
// operand width like SPIR-V/HLSL do, not at the `int` width that C++ integer promotion
// would give on the CPU and CUDA targets (#14832).

//TEST(compute):COMPARE_COMPUTE(targets=cpu+vk, filecheck-buffer=CHECK):-output-using-type
//TEST_INPUT:ubuffer(data=[0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // Reading the buffer keeps the values from being folded at compile time.
    uint8_t a = uint8_t(255 + outputBuffer[0]);
    int8_t b = int8_t(127 + outputBuffer[0]);

    outputBuffer[0] = (a + uint8_t(1) == uint8_t(0)) ? 1 : 0; // expected 1
    outputBuffer[1] = int(a * uint8_t(2));                    // expected 254
    outputBuffer[2] = int(b + int8_t(1));                     // expected -128
    outputBuffer[3] = int(~a);                                // expected 0
}
// CHECK: 1
// CHECK-NEXT: 254
// CHECK-NEXT: -128
// CHECK-NEXT: 0
