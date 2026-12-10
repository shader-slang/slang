// Verify that `generate` and `map` on arrays produce their result with a single `generateArray`
// or `mapArray` instruction, and that no such instruction is left once the pass that turns them
// into loops has run. `sumFrom` is only ever passed as a value, so no pass reaches its
// instructions before that one.

//TEST:SIMPLE(filecheck=CHECK):-target hlsl -entry computeMain -stage compute -experimental-feature -dump-ir-before specializeModule -dump-ir-after lowerGenerateAndMapArray

// CHECK: ### BEFORE specializeModule:
// CHECK-DAG: = generateArray(
// CHECK-DAG: = mapArray(
// CHECK: ### AFTER lowerGenerateAndMapArray:
// CHECK-NOT: = generateArray(
// CHECK-NOT: = mapArray(

import slang.functional;

RWStructuredBuffer<int> outputBuffer;

int twice(int value)
{
    return value * 2;
}

// Returns the sum of `2 * (base + i)` for `i` from 0 to 3, which is `8 * base + 12`.
int sumFrom(int base)
{
    let generated = Array<int, 4>.generate((int index) => base + index);
    let mapped = generated.map(twice);
    return mapped[0] + mapped[1] + mapped[2] + mapped[3];
}

int applyTwice(functype(int) -> int function, int value)
{
    return function(function(value));
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    int base = outputBuffer[0];
    let generated = Array<int, 4>.generate((int index) => base + index);
    let mapped = generated.map((int value) => value + base);
    outputBuffer[0] = mapped[3] + applyTwice(sumFrom, base);
}
