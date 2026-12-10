// Verify the IR that `generate` and `map` on arrays go through:
//
// * each one produces its result with a single `generateComposite` or `mapComposite`
//   instruction;
// * the pass that runs before specialization turns every such instruction into a loop that is
//   marked `[loopIndependentIterations]`; and
// * the mark is still on the loop once the array operation has been specialized, inlined into
//   `computeMain` and simplified, in the IR that reaches the target emitter.

//TEST:SIMPLE(filecheck=CHECK):-target hlsl -entry computeMain -stage compute -experimental-feature -dump-ir-before lowerGenerateAndMapComposite -dump-ir-after lowerGenerateAndMapComposite
//TEST:SIMPLE(filecheck=LOOP):-target hlsl -entry computeMain -stage compute -experimental-feature -dump-ir-after lowerGenerateAndMapComposite
//TEST:SIMPLE(filecheck=EMIT):-target hlsl -entry computeMain -stage compute -experimental-feature -dump-ir-after checkUnsupportedInst

// CHECK: ### BEFORE lowerGenerateAndMapComposite:
// CHECK-DAG: = generateComposite(
// CHECK-DAG: = mapComposite(
// CHECK: ### AFTER lowerGenerateAndMapComposite:
// CHECK-NOT: = generateComposite(
// CHECK-NOT: = mapComposite(

// LOOP: ### AFTER lowerGenerateAndMapComposite:
// LOOP: [loopIndependentIterations]
// LOOP-NEXT: loop(
// LOOP: [loopIndependentIterations]
// LOOP-NEXT: loop(
// LOOP: [loopIndependentIterations]
// LOOP-NEXT: loop(

// EMIT: ### AFTER checkUnsupportedInst:
// EMIT: func %computeMain{{[[:space:]]*}}: Func(Void)
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: loop(
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: loop(
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: loop(

import slang.functional;

RWStructuredBuffer<int> outputBuffer;

// Returns `2 * value`.
int twice(int value)
{
    return value * 2;
}

// Writes `4 * base + 6`: element 3 of the array whose element `i` is `2 * (2 * base + i)`,
// which is built with one `generate` and two `map` calls.
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    int base = outputBuffer[0];
    let generated = Array<int, 4>.generate((int index) => base + index);
    let mappedByLambda = generated.map((int value) => value + base);
    let mappedByFunction = mappedByLambda.map(twice);
    outputBuffer[0] = mappedByFunction[3];
}
