// Integer `mad`, and `mad` on float matrices, compile for WGSL and Metal and compute
// `mvalue * avalue + bvalue` in the operand type. WGSL and Metal `fma` take floating-point
// operands only, so the integer overloads emit a multiply and an add.

//TEST:COMPARE_COMPUTE(targets=vk+metal+wgpu):

//TEST:SIMPLE(filecheck=WGSL):-target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=METAL):-target metal -entry computeMain -stage compute
// The integer overloads return the multiply-add; the float matrix rows call `fma`.
// WGSL-DAG: return mvalue{{[_0-9]*}} * avalue{{[_0-9]*}} + bvalue
// WGSL-DAG: = fma(mvalue
// WGSL: @compute
// METAL-DAG: return mvalue{{[_0-9]*}} * avalue{{[_0-9]*}} + bvalue
// METAL-DAG: = fma(mvalue
// METAL: computeMain

// Every `mad` call has an operand loaded from a buffer, so none of them is constant-folded.
// Each result is stored as an int; the expected values are in the .expected.txt file as hex.
//TEST_INPUT:ubuffer(data=[0xFFFFFFFF 3 5 0xFFFFFFF9 6 2 10 7], stride=4):name=inBuf
RWStructuredBuffer<uint> inBuf;
//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outBuf
RWStructuredBuffer<int> outBuf;

[numthreads(1, 1, 1)]
void computeMain()
{
    uint allOnes = inBuf[0];
    uint three = inBuf[1];
    uint five = inBuf[2];
    int minusSeven = int(inBuf[3]);
    int six = int(inBuf[4]);
    uint two = inBuf[5];
    uint ten = inBuf[6];
    uint seven = inBuf[7];

    // 0xFFFFFFFF * 3 + 5 wraps to 2.
    outBuf[0] = int(mad(allOnes, three, five));
    // -7 * 6 + 5 = -37.
    outBuf[1] = mad(minusSeven, six, int(five));

    // (2, 8, 7): 2 * 0xFFFFFFFF + 10 wraps to 8.
    uint3 u3 = mad(uint3(allOnes, two, seven), uint3(three, allOnes, 1), uint3(five, ten, 0));
    outBuf[2] = int(u3.x);
    outBuf[3] = int(u3.y);
    outBuf[4] = int(u3.z);

    // (-16, -43, 1, 299).
    int4 i4 = mad(
        int4(minusSeven, six, -1, 100),
        int4(int(three), -8, -1, 3),
        int4(int(five), int(five), 0, -1));
    outBuf[5] = i4.x;
    outBuf[6] = i4.y;
    outBuf[7] = i4.z;
    outBuf[8] = i4.w;

    // Rows (-37, 10) and (-5, -6).
    int2x2 i22 = mad(
        int2x2(minusSeven, int(two), int(three), 4),
        int2x2(six, int(five), -2, 1),
        int2x2(int(five), 0, 1, -10));
    outBuf[9] = i22[0][0];
    outBuf[10] = i22[0][1];
    outBuf[11] = i22[1][0];
    outBuf[12] = i22[1][1];

    // Float matrix: rows (3 * 0.5 + 0.25, 2 * 2 + 1) = (1.75, 5) and (7 * -1 + 0, 10 * 0.25 + 0.5)
    // = (-7, 3), each scaled by 4 before the int conversion.
    float2x2 f22 = mad(
        float2x2(float(three), float(two), float(seven), float(ten)),
        float2x2(0.5, 2.0, -1.0, 0.25),
        float2x2(0.25, 1.0, 0.0, 0.5));
    outBuf[13] = int(f22[0][0] * 4.0f);
    outBuf[14] = int(f22[0][1] * 4.0f);
    outBuf[15] = int(f22[1][0] * 4.0f) + int(f22[1][1] * 4.0f);
}
