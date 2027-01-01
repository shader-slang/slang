// On the CPU targets each thread of a group is its own one-lane wave, so reductions
// return the thread's own value, not the group's. This stays CPU-only: on a GPU the four
// threads share a wave.

//TEST:COMPARE_COMPUTE_EX(targets=cpu, filecheck-buffer=BUF):-compute -shaderobj -output-using-type

//TEST_INPUT:ubuffer(data=[0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

[numthreads(4, 1, 1)]
void computeMain(uint3 tid: SV_DispatchThreadID)
{
    int x = int(tid.x) * 10 + 1;
    uint base = tid.x * 4;
    outputBuffer[base + 0] = int(WaveGetLaneCount());
    outputBuffer[base + 1] = int(WaveGetLaneIndex());
    outputBuffer[base + 2] = WaveActiveSum(x);
    outputBuffer[base + 3] = WaveReadLaneFirst(x);
}

// BUF: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}11{{$}}
// BUF-NEXT: {{^}}11{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}21{{$}}
// BUF-NEXT: {{^}}21{{$}}
// BUF-NEXT: {{^}}1{{$}}
// BUF-NEXT: {{^}}0{{$}}
// BUF-NEXT: {{^}}31{{$}}
// BUF-NEXT: {{^}}31{{$}}
