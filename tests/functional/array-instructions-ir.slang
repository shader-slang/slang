// Verify the IR that `generate` and `map` on arrays go through:
//
// * each one produces its result with a single `generateComposite` or `mapComposite`
//   instruction;
// * the pass that runs before specialization turns every such instruction into a loop that is
//   marked `[loopIndependentIterations]` and has the element count as its `[loopMaxIters]` bound,
//   which reverse-mode differentiation requires of every loop;
// * for an array of more than 8 elements, both marks are still on the loop once the array
//   operation has been specialized, inlined into `computeMain` and simplified, in the IR that
//   reaches the target emitter; and
// * for an array of at most 8 elements, the loop is unrolled into one call per element.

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
// LOOP: [loopMaxIters(
// LOOP-NEXT: [loopIndependentIterations]
// LOOP-NEXT: loop(
// LOOP: [loopMaxIters(
// LOOP-NEXT: [loopIndependentIterations]
// LOOP-NEXT: loop(
// LOOP: [loopMaxIters(
// LOOP-NEXT: [loopIndependentIterations]
// LOOP-NEXT: loop(

// EMIT: ### AFTER checkUnsupportedInst:
// EMIT: func %computeMain{{[[:space:]]*}}: Func(Void)
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: [loopMaxIters(9 : Int)]
// EMIT-NEXT: loop(
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: [loopMaxIters(9 : Int)]
// EMIT-NEXT: loop(
// EMIT: [loopIndependentIterations]
// EMIT-NEXT: [loopMaxIters(9 : Int)]
// EMIT-NEXT: loop(
// EMIT-NOT: [loopIndependentIterations]
// EMIT-COUNT-8: call %thrice(
// EMIT-NOT: call %thrice(

import slang.functional;

RWStructuredBuffer<int> outputBuffer;

// Returns `2 * value`.
int twice(int value)
{
    return value * 2;
}

// Returns `3 * value`.
int thrice(int value)
{
    return value * 3;
}

// Writes `4 * base + 3 * (base - 7) + 16`. The first term is element 8 of a 9-element array
// whose element `i` is `2 * (2 * base + i)`, which is built with one `generate` and two `map`
// calls that stay loops. The second term is element 7 of an 8-element array whose element `i`
// is `3 * (base - i)`, which is built with one `generate` and one `map` call that are unrolled.
[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    int base = outputBuffer[0];
    let generated = Array<int, 9>.generate((int index) => base + index);
    let mappedByLambda = generated.map((int value) => value + base);
    let mappedByFunction = mappedByLambda.map(twice);

    let smallGenerated = Array<int, 8>.generate((int index) => base - index);
    let smallMapped = smallGenerated.map(thrice);

    outputBuffer[0] = mappedByFunction[8] + smallMapped[7];
}
