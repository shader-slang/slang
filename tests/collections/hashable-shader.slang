//TEST:SIMPLE(filecheck=CHECK):-target spirv -stage compute -entry computeMain -experimental-feature

// `IHashable` and the conformances of the builtin integer types need no heap, so a shader can
// use them, unlike the containers of the module.

import slang.collections;

RWStructuredBuffer<int> outputBuffer;

struct Cell : IHashable
{
    int x;
    int y;
    bool equals(Cell other) { return x == other.x && y == other.y; }
    uint getHashCode() { return x.getHashCode() * 31u + y.getHashCode(); }
}

bool sameKey<K : IHashable>(K a, K b)
{
    return a.equals(b) && a.getHashCode() == b.getHashCode();
}

// CHECK: OpEntryPoint GLCompute %computeMain "main"
[numthreads(1, 1, 1)]
void computeMain()
{
    Cell a = { 1, 2 };
    Cell b = { outputBuffer[1], 2 };
    outputBuffer[0] = int(sameKey(a, b)) + int(sameKey(3, outputBuffer[2]));
}
