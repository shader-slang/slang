// Expanding a concrete tuple value into call arguments moves the tuple into a temporary. When
// the call is the initial value of a field, the temporary is local to the initializer
// expression: it is not another field of the `struct`.

//TEST:COMPARE_COMPUTE(targets=cpu, filecheck-buffer=BUF): -output-using-type
//TEST:SIMPLE(filecheck=HLSL): -target hlsl -stage compute -entry computeMain

#lang 2026

int add(int x, float y)
{
    return x + int(y);
}

Tuple<expand each Tuple<int, float>> makePair()
{
    return (2, 3.0f);
}

// HLSL: struct S_0
// HLSL-NEXT: {
// HLSL-NEXT: int a_{{[0-9]+}};
// HLSL-NEXT: int x_{{[0-9]+}};
// HLSL-NEXT: };
struct S
{
    int a = 1;
    int x = add(expand each makePair());
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    S s = S();
    // BUF: 6
    outputBuffer[0] = s.a + s.x;
    // BUF-NEXT: 8
    outputBuffer[1] = sizeof(S);
}
