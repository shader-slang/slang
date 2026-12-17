// SCCP folds vector and matrix arithmetic on constant operands component-wise, like it already
// does for scalars. A module-scope `static const` whose initializer is a vector or matrix
// operation on all-constant operands folds to a `makeVector`/`makeMatrix` tree of element
// literals, so every target can emit it as constant data instead of computing it at run time.
// The vectors are consumed through a runtime index so their folded trees stay in the IR as
// constant tables. (shader-slang/slang#14468)

//TEST:SIMPLE(filecheck=CHECK): -target cuda -entry computeMain -stage compute -dump-ir-after simplifyIR

RWStructuredBuffer<int> outputBuffer;

static const int2 kChain[2] = { int2(10, 7) + int2(4, 2) * int2(3, 5), int2(9, 9) };
static const int2 kNeg[2] = { -int2(10, 7), int2(9, 9) };
static const int2 kShl[2] = { int2(10, 7) << int2(1, 1), int2(9, 9) };
static const float2x2 kMatrixScalar = float2x2(1, 2, 3, 4) * 2.0;
static const float2x2 kMatrixMatrix = float2x2(1, 2, 3, 4) * float2x2(5, 6, 7, 8);

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    // Every initializer above is an operation on all-constant operands, so it must fold to a
    // constant make-tree in the IR. The `CHECK` lines pin the folded element values in the
    // order the module prints them (reverse declaration order); none of them appears on
    // master, where the operations survive as `add`, `mul`, `shl`, `neg`, `cmpLT`, `cmpEQ`
    // and matrix `mul` instructions.

    // The `*` operator on matrices is component-wise (the matrix-product `mul()` intrinsic
    // lowers to a call, not to a `mul` instruction), so it folds element-wise too.
    //CHECK: makeMatrix(5 : Float, 12 : Float, 21 : Float, 32 : Float)
    //CHECK: makeMatrix(2 : Float, 4 : Float, 6 : Float, 8 : Float)
    //CHECK: makeVector(20 : Int, 14 : Int)
    //CHECK: makeVector(-10 : Int, -7 : Int)
    // Folds chain: the inner `mul` folds first, then the `add` consumes its result.
    //CHECK: makeVector(22 : Int, 17 : Int)

    uint i = tid.x;
    outputBuffer[0] = kChain[i].x;
    outputBuffer[1] = kNeg[i].x;
    outputBuffer[2] = kShl[i].y;
    outputBuffer[3] = int(kMatrixScalar[0][0]);
    outputBuffer[4] = int(kMatrixMatrix[1][1]);
}
