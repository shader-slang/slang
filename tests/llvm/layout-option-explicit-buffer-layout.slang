//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-scalar-layout

// A constant buffer with an explicit layout on an LLVM target, with and without a layout option.
// The host fills the buffer by the offsets that reflection reports, and reflection applies a
// layout option before the layout that the buffer names, so the generated code has to as well:
// `b` is at offset 16 without an option and at offset 4 with `-fvk-use-scalar-layout`.

struct S
{
    int a;
    int3 b;
    int c;
}

//TEST_INPUT:set gExplicit = new S{1, [2, 3, 4], 5}
ConstantBuffer<S, Std430DataLayout> gExplicit;

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 1
    // CHECK-NEXT: 2
    // CHECK-NEXT: 3
    // CHECK-NEXT: 4
    // CHECK-NEXT: 5
    outputBuffer[0] = gExplicit.a;
    outputBuffer[1] = gExplicit.b.x;
    outputBuffer[2] = gExplicit.b.y;
    outputBuffer[3] = gExplicit.b.z;
    outputBuffer[4] = gExplicit.c;
}
