//TEST:SIMPLE(filecheck=CHECK):-target spirv -stage compute -entry computeMain -experimental-feature

// `IHashable`, `combineHash`, the conformances of the builtin value types and the methods that
// the compiler provides for a struct need no heap, so a shader can use them, unlike the
// containers of the module.

import slang.collections;

RWStructuredBuffer<int> outputBuffer;

enum Kind
{
    Solid,
    Liquid,
}

struct Cell : IHashable
{
    int x;
    float weight;
    int2 position;
    Kind kind;
    Optional<int> owner;
}

bool sameKey<K : IHashable>(K a, K b)
{
    return a.isIdenticalTo(b) && a.getHashCode() == b.getHashCode();
}

// CHECK: OpEntryPoint GLCompute %computeMain "main"
[numthreads(1, 1, 1)]
void computeMain()
{
    Cell a = { 1, 0.5, int2(1, 2), Kind.Solid, none };
    Cell b = { outputBuffer[1], 0.5, int2(1, 2), Kind.Solid, none };
    int result = int(sameKey(a, b));
    result += int(sameKey(3, outputBuffer[2]));
    result += int(sameKey(makeTuple(1, 2.0f), makeTuple(outputBuffer[3], 2.0f)));
    result += int(sameKey(float3(1, 2, 3), float3(1, 2, float(outputBuffer[4]))));
    result += int(combineHash(HashCode(outputBuffer[5]), 2));
    outputBuffer[0] = result;
}
