//TEST:SIMPLE(filecheck=CHECK):-target hlsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=CHECK):-target glsl -stage compute -entry computeMain
//TEST:SIMPLE(filecheck=CHECK):-target cpp -stage compute -entry computeMain

// A class that the generated code does not use is no error on a target without class support.
// The class and the destroy function that semantic checking adds to it are dead code, so
// neither reaches the output.

class Counter
{
    int value;
    __init(int start) { value = start; }
}

int readCounter(Counter counter)
{
    return counter.value;
}

RWStructuredBuffer<int> outputBuffer;

//CHECK-NOT: Counter
//CHECK-NOT: destroy
//CHECK: outputBuffer
//CHECK-NOT: Counter
//CHECK-NOT: destroy
[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = 4;
}
