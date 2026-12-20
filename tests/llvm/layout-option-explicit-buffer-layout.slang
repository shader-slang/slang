//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-scalar-layout
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-c-layout
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-scalar-layout -xslang -fvk-use-c-layout
//TEST:COMPARE_COMPUTE(targets=llvm, filecheck-buffer=CHECK):-xslang -fvk-use-dx-layout

// A constant buffer with an explicit layout on an LLVM target, with and without a layout option.
// The host fills the buffer by the offsets that reflection reports, so the generated code has to
// choose the layout as reflection does: the scalar layout option comes first, then the C layout
// option, then the layout that the buffer names, and `-fvk-use-dx-layout` does not change it.
//
// The three layouts put the fields at different offsets:
//
//              b    inner   after
//     std430   16   32      48
//     scalar    4   16      28
//     C         4   16      32

// The end of `Inner` tells the scalar layout from the other two: its size is 12 bytes with the
// scalar layout, which adds no padding at the end of a struct, and 16 bytes with std430 and C.
struct Inner
{
    int64_t wide;
    int narrow;
}

// `b` tells std430, which aligns a vector of three `int` to 16 bytes, from the scalar and the C
// layout, which align it to 4 bytes; `after` is at the end of `inner`, whose size differs.
struct S
{
    int a;
    int3 b;
    Inner inner;
    int after;
}

//TEST_INPUT:set gExplicit = new S{1, [2, 3, 4], {5, 6}, 7}
ConstantBuffer<S, Std430DataLayout> gExplicit;

//TEST_INPUT:set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 1
    // CHECK-NEXT: 2
    // CHECK-NEXT: 3
    // CHECK-NEXT: 4
    // CHECK-NEXT: 5
    // CHECK-NEXT: 6
    // CHECK-NEXT: 7
    outputBuffer[0] = gExplicit.a;
    outputBuffer[1] = gExplicit.b.x;
    outputBuffer[2] = gExplicit.b.y;
    outputBuffer[3] = gExplicit.b.z;
    outputBuffer[4] = int(gExplicit.inner.wide);
    outputBuffer[5] = gExplicit.inner.narrow;
    outputBuffer[6] = gExplicit.after;
}
