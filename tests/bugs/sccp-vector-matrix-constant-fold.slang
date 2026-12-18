// SCCP folds vector and matrix arithmetic on constant operands component-wise, like it already
// does for scalars. A module-scope `static const` whose initializer is a vector or matrix
// operation on all-constant operands folds to a `makeVector`/`makeMatrix` tree of element
// literals, so every target can emit it as constant data instead of computing it at run time.
// The arrays are consumed through a runtime index so their folded trees stay in the IR for
// the `CHECK` lines (a direct element use would scalarize into the consumer and DCE the tree).
// (shader-slang/slang#14468)

//TEST:SIMPLE(filecheck=CHECK): -target cuda -entry computeMain -stage compute -dump-ir-after simplifyIR

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF):-output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer

RWStructuredBuffer<int> outputBuffer;

static const int2 kDiv[2] = { int2(10, 7) / int2(4, 2), int2(9, 9) };
static const int2 kScalarDiv[2] = { int2(10, 7) / 2, int2(9, 9) };
static const int2 kSplatDiv[2] = { int2(10, 7) / int2(2), int2(9, 9) };
static const int2 kChain[2] = { int2(10, 7) + int2(4, 2) * int2(3, 5), int2(9, 9) };
static const int2 kNeg[2] = { -int2(10, 7), int2(9, 9) };
static const int2 kSub[2] = { int2(10, 7) - int2(1, 2), int2(9, 9) };
static const int2 kScalarLeft[2] = { 2 - int2(1, 2), int2(9, 9) };
static const int2 kVecScalar[2] = { int2(10, 7) * 3, int2(9, 9) };
static const int2 kShl[2] = { int2(10, 7) << int2(1, 1), int2(9, 9) };
static const int2 kRsh[2] = { int2(-8, 16) >> int2(1, 2), int2(9, 9) };
static const uint2 kBitAnd[2] = { uint2(0xF0, 0x0F) & uint2(0xCC, 0xCC), uint2(9, 9) };
static const uint2 kBitOr[2] = { uint2(0xF0, 0x0F) | uint2(0xCC, 0xCC), uint2(9, 9) };
static const uint2 kBitXor[2] = { uint2(0xF0, 0x0F) ^ uint2(0xCC, 0xCC), uint2(9, 9) };
static const int2 kBitNot[2] = { ~int2(0, -1), int2(9, 9) };
static const int2 kRem[2] = { int2(10, 7) % int2(4, 2), int2(9, 9) };
static const bool2 kAnd[2] = { bool2(true, false) && bool2(true, true), bool2(false, false) };
static const bool2 kOr[2] = { bool2(true, false) || bool2(false, false), bool2(false, false) };
static const bool2 kNot[2] = { !bool2(true, false), bool2(false, false) };
static const bool2 kLess[2] = { int2(10, 7) < int2(4, 9), bool2(false, false) };
static const bool2 kEql[2] = { int2(10, 7) == int2(10, 7), bool2(false, false) };
static const bool2 kNeq[2] = { int2(10, 7) != int2(4, 7), bool2(false, false) };
static const bool2 kGreater[2] = { int2(10, 7) > int2(4, 9), bool2(false, false) };
static const bool2 kLeq[2] = { int2(10, 7) <= int2(10, 9), bool2(false, false) };
static const bool2 kGeq[2] = { int2(10, 7) >= int2(4, 7), bool2(false, false) };
static const float2 kFDiv[2] = { float2(8, 6) / float2(4, 2), float2(9, 9) };
static const float2 kFRem[2] = { float2(7, 5) % float2(2, 2), float2(9, 9) };
static const bool kFlag = true;
static const int2 kSelectScalar[2] = { select(kFlag, int2(5, 6), int2(7, 8)), int2(9, 9) };
static const bool2 kCond = bool2(true, false);
static const int2 kSelectElement[2] = { select(kCond, int2(1, 2), int2(3, 4)), int2(9, 9) };
static const float2x2 kMatrixScalar = float2x2(1, 2, 3, 4) * 2.0;
static const float2x2 kMatrixMatrix = float2x2(1, 2, 3, 4) * float2x2(5, 6, 7, 8);
static const int2x2 kMatrixDiv = int2x2(1, 2, 3, 4) / int2x2(1, 2, 1, 2);
static const float2x2 kMatrixSplatDiv = float2x2(1, 2, 3, 4) / float2x2(2.0);
static const float2x2 kRowForm = float2x2(float2(1, 2), float2(3, 4)) * 2.0;

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    // The `CHECK` lines pin the folded element values in the order the module prints the
    // global constants; without this change every initializer survives as a `div`, `rem`,
    // `sub`, `shl`, `rsh`, `neg`, `not`, `and`, `or`, `xor`, comparison or matrix `mul`
    // instruction.

    //CHECK: makeMatrix(1 : Int, 1 : Int, 3 : Int, 2 : Int)
    //CHECK: makeMatrix(5 : Float, 12 : Float, 21 : Float, 32 : Float)
    //CHECK: makeMatrix(2 : Float, 4 : Float, 6 : Float, 8 : Float)
    //CHECK: makeVector(1 : Int, 4 : Int)
    //CHECK: makeVector(5 : Int, 6 : Int)
    //CHECK: makeVector(2 : Float, 3 : Float)
    //CHECK: makeVector(1 : Float, 1 : Float)
    //CHECK: makeVector(true, true)
    //CHECK: makeVector(true, true)
    //CHECK: makeVector(true, false)
    //CHECK: makeVector(true, false)
    //CHECK: makeVector(true, true)
    //CHECK: makeVector(false, true)
    //CHECK: makeVector(false, true)
    //CHECK: makeVector(true, false)
    //CHECK: makeVector(true, false)
    //CHECK: makeVector(2 : Int, 1 : Int)
    //CHECK: makeVector(-1 : Int, 0 : Int)
    //CHECK: makeVector(60 : UInt, 195 : UInt)
    //CHECK: makeVector(252 : UInt, 207 : UInt)
    //CHECK: makeVector(192 : UInt, 12 : UInt)
    //CHECK: makeVector(-4 : Int, 4 : Int)
    //CHECK: makeVector(20 : Int, 14 : Int)
    //CHECK: makeVector(30 : Int, 21 : Int)
    //CHECK: makeVector(1 : Int, 0 : Int)
    //CHECK: makeVector(9 : Int, 5 : Int)
    //CHECK: makeVector(-10 : Int, -7 : Int)
    //CHECK: makeVector(22 : Int, 17 : Int)
    //CHECK: makeVector(5 : Int, 3 : Int)
    //CHECK: makeVector(5 : Int, 3 : Int)
    //CHECK: makeVector(2 : Int, 3 : Int)
    // A single-scalar matrix constructor is a constant splat: its scalar broadcasts.
    //CHECK: makeMatrix(0.5 : Float, 1 : Float, 1.5 : Float, 2 : Float)
    // A row-form matrix operand (one vector per row) is deliberately not folded: the
    // component-wise fold only consumes flat element lists, so the multiply survives.
    //CHECK: = mul(

    uint i = tid.x;
    // The row-form multiply cannot fold, so this store keeps it alive in the dump; its
    // value is the elementwise product at run time.
    outputBuffer[32] = int(kRowForm[0][0]);
    //BUF-NEXT: 2
    outputBuffer[33] = int(kMatrixSplatDiv[0][0]);
    //BUF-NEXT: 0
    outputBuffer[0] = kDiv[i].x;
    //BUF: type: int32_t
    //BUF-NEXT: 2
    outputBuffer[1] = kScalarDiv[i].y;
    //BUF-NEXT: 3
    outputBuffer[2] = kSplatDiv[i].x;
    //BUF-NEXT: 5
    outputBuffer[3] = kChain[i].x;
    //BUF-NEXT: 22
    outputBuffer[4] = kNeg[i].x;
    //BUF-NEXT: -10
    outputBuffer[5] = kSub[i].x;
    //BUF-NEXT: 9
    outputBuffer[6] = kScalarLeft[i].x;
    //BUF-NEXT: 1
    outputBuffer[7] = kVecScalar[i].x;
    //BUF-NEXT: 30
    outputBuffer[8] = kShl[i].y;
    //BUF-NEXT: 14
    outputBuffer[9] = kRsh[i].x;
    //BUF-NEXT: -4
    outputBuffer[10] = int(kBitAnd[i].x);
    //BUF-NEXT: 192
    outputBuffer[11] = int(kBitOr[i].x);
    //BUF-NEXT: 252
    outputBuffer[12] = int(kBitXor[i].x);
    //BUF-NEXT: 60
    outputBuffer[13] = kBitNot[i].x;
    //BUF-NEXT: -1
    outputBuffer[14] = kRem[i].x;
    //BUF-NEXT: 2
    outputBuffer[15] = int(kAnd[i].x);
    //BUF-NEXT: 1
    outputBuffer[16] = int(kOr[i].x);
    //BUF-NEXT: 1
    outputBuffer[17] = int(kNot[i].y);
    //BUF-NEXT: 1
    outputBuffer[18] = int(kLess[i].y);
    //BUF-NEXT: 1
    outputBuffer[19] = int(kEql[i].x);
    //BUF-NEXT: 1
    outputBuffer[20] = int(kNeq[i].x);
    //BUF-NEXT: 1
    outputBuffer[21] = int(kGreater[i].x);
    //BUF-NEXT: 1
    outputBuffer[22] = int(kLeq[i].x);
    //BUF-NEXT: 1
    outputBuffer[23] = int(kGeq[i].x);
    //BUF-NEXT: 1
    outputBuffer[24] = int(kFRem[i].x);
    //BUF-NEXT: 1
    outputBuffer[25] = int(kFDiv[i].x);
    //BUF-NEXT: 2
    const float2 kFInf = float2(1, 0) / float2(0, 0);
    outputBuffer[26] = isinf(kFInf.x) ? 1 : 0;
    //BUF-NEXT: 1
    outputBuffer[27] = kSelectScalar[i].x;
    //BUF-NEXT: 5
    outputBuffer[28] = kSelectElement[i].y;
    //BUF-NEXT: 4
    outputBuffer[29] = int(kMatrixScalar[0][0]);
    //BUF-NEXT: 2
    outputBuffer[30] = int(kMatrixMatrix[1][1]);
    //BUF-NEXT: 32
    outputBuffer[31] = int(kMatrixDiv[0][0]);
    //BUF-NEXT: 1
}
