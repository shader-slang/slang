// On the C++ CPU targets every thread is a wave of one lane. This test runs on the CPU only.

//TEST:COMPARE_COMPUTE_EX(targets=cpu, filecheck-buffer=BUF):-compute -shaderobj -output-using-type
//TEST:SIMPLE(filecheck=CPP):-target cpp -stage compute -entry computeMain

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// The C++ targets define a wave as exactly one lane.
bool hasExpectedLaneCount()
{
    return WaveGetLaneCount() == 1;
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int x = int(tid.x) + 5;
    float f = float(x) * 0.5f;
    int3 v = int3(x, x + 1, x + 2);

    outputBuffer[0] = hasExpectedLaneCount() ? 1 : 0;
    outputBuffer[1] = int(WaveGetLaneIndex());
    outputBuffer[2] = WaveIsFirstLane() ? 1 : 0;
    outputBuffer[3] = WaveActiveSum(x);
    outputBuffer[4] = WaveActiveProduct(x);
    outputBuffer[5] = WaveActiveMin(x);
    outputBuffer[6] = WaveActiveMax(x);
    outputBuffer[7] = WaveActiveBitOr(x);
    outputBuffer[8] = int(WaveActiveSum(f) * 2.0f);
    outputBuffer[9] = WaveActiveSum(v).z;
    outputBuffer[10] = WavePrefixSum(x);
    outputBuffer[11] = WavePrefixProduct(x);
    outputBuffer[12] = int(WavePrefixCountBits(true));
    outputBuffer[13] = int(WaveActiveCountBits(true));
    outputBuffer[14] = int(WaveActiveBallot(true).x);
    outputBuffer[15] = WaveActiveAllTrue(x == 5) ? 1 : 0;
    outputBuffer[16] = WaveActiveAnyTrue(x == 6) ? 1 : 0;
    outputBuffer[17] = WaveActiveAllEqual(v) ? 1 : 0;
    outputBuffer[18] = WaveReadLaneFirst(x);
    outputBuffer[19] = WaveReadLaneAt(v, 0).y;
    outputBuffer[20] = WavePrefixSum(v).x;
    outputBuffer[21] = WaveActiveBitAnd(x) + WaveActiveBitXor(x);
    outputBuffer[22] = WaveActiveMin(v).y + WaveActiveMax(v).z;

    // The matrix overloads: most map over their rows, WaveActiveAllEqual has its own arm.
    int2x2 m = int2x2(x, x + 1, x + 2, x + 3);
    outputBuffer[23] = WaveActiveSum(m)[1][1];
    outputBuffer[24] = WaveActiveProduct(m)[0][1];
    outputBuffer[25] = WaveActiveMin(m)[1][0];
    outputBuffer[26] = WaveActiveMax(m)[1][1];
    outputBuffer[27] = WaveActiveBitAnd(m)[0][0] + WaveActiveBitOr(m)[0][1] + WaveActiveBitXor(m)[1][0];
    outputBuffer[28] = WaveActiveAllEqual(m) ? 1 : 0;
    outputBuffer[29] = WaveReadLaneFirst(m)[1][0];
    outputBuffer[30] = WaveReadLaneAt(m, 0)[1][1];
    outputBuffer[31] = WavePrefixSum(m)[1][1];
    outputBuffer[32] = WavePrefixProduct(m)[0][0];
}

// BUF: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}7{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}5{{$}}
// BUF-NEXT: {{^}}6{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}10{{$}}
// BUF-NEXT: {{^}}13{{$}}
// BUF-NEXT: {{^}}8{{$}}
// BUF-NEXT: {{^}}6{{$}}
// BUF-NEXT: {{^}}7{{$}}
// BUF-NEXT: {{^}}8{{$}}
// BUF-NEXT: {{^}}18{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}7{{$}}
// BUF-NEXT: {{^}}8{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}

// CPP: computeMain
