// Verify `map` and `generate` when the calls involved are indirect: the function object is
// chosen at run time, so that every call the array operation makes is dynamically dispatched;
// one array operation runs inside the function of another; and the function that uses an array
// operation is itself passed as a value. An array of at most 8 elements is built with one
// statement per element and a larger one with a loop, so the dynamically dispatched calls are
// made from both kinds of code.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -Xslang -experimental-feature

// CHECK: type: int32_t
// CHECK-NEXT: 14
// CHECK-NEXT: 20
// CHECK-NEXT: 10
// CHECK-NEXT: 12
// CHECK-NEXT: 1
// CHECK-NEXT: 10
// CHECK-NEXT: 21
// CHECK-NEXT: 45
// CHECK-NEXT: 46
// CHECK-NEXT: 65
// CHECK-NEXT: 180

//TEST_INPUT:ubuffer(data=[0 1 1 0 0 0 0 0 0 0 0], stride=4):out,name=outputBuffer

import slang.functional;

RWStructuredBuffer<int> outputBuffer;

// A function object that adds one to its argument.
struct AddOne : IFunc<int, int>
{
    int operator()(int value) { return value + 1; }
}

// A function object that doubles its argument.
struct Twice : IFunc<int, int>
{
    int operator()(int value) { return value * 2; }
}

// Returns `AddOne` for selector 0 and `Twice` otherwise, as a value whose type is known only at
// run time.
IFunc<int, int> pick(int selector)
{
    if (selector == 0)
        return AddOne();
    return Twice();
}

// Returns the sum of `function(values[i])` over the four values.
int sumOfMapped<F : IFunc<int, int>>(F function, int values[4])
{
    let mapped = values.map(function);
    return mapped[0] + mapped[1] + mapped[2] + mapped[3];
}

// Returns the sum of `function(i)` for `i` from 0 to 3.
int sumOfGenerated<F : IFunc<int, int>>(F function)
{
    let generated = Array<int, 4>.generate(function);
    return generated[0] + generated[1] + generated[2] + generated[3];
}

// Returns the sum of `function(function(i))` for `i` from 0 to 9. The arrays have more than 8
// elements, so each one is built with a loop.
int sumOfMappedInLoop<F : IFunc<int, int>>(F function)
{
    let generated = Array<int, 10>.generate(function);
    let mapped = generated.map(function);
    int sum = 0;
    for (int i = 0; i < 10; ++i)
        sum += mapped[i];
    return sum;
}

// Returns `row` with one added to each element.
Array<int, 2> incrementRow(Array<int, 2> row)
{
    return row.map((int value) => value + 1);
}

// Returns the sum of `base + i` for `i` from 0 to 3.
int sumFrom(int base)
{
    let generated = Array<int, 4>.generate((int index) => base + index);
    return generated[0] + generated[1] + generated[2] + generated[3];
}

int applyTwice(functype(int) -> int function, int value)
{
    return function(function(value));
}

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    int firstSelector = outputBuffer[0];
    int secondSelector = outputBuffer[1];
    int firstBase = outputBuffer[2];
    int values[4] = { 1, 2, 3, 4 };

    outputBuffer[0] = sumOfMapped(pick(firstSelector), values);
    outputBuffer[1] = sumOfMapped(pick(secondSelector), values);
    outputBuffer[2] = sumOfGenerated(pick(firstSelector));
    outputBuffer[3] = sumOfGenerated(pick(secondSelector));

    let nested = Array<Array<int, 2>, 3>.generate(
        (int row) => Array<int, 2>.generate((int column) => row * 10 + column));
    outputBuffer[4] = nested[0][1];
    outputBuffer[5] = nested[1][0];
    outputBuffer[6] = nested[2][1];

    let nestedMapped = nested.map(incrementRow);
    outputBuffer[7] = nestedMapped[1][0] + nestedMapped[1][1] + nestedMapped[2][1];

    outputBuffer[8] = applyTwice(sumFrom, firstBase);

    outputBuffer[9] = sumOfMappedInLoop(pick(firstSelector));
    outputBuffer[10] = sumOfMappedInLoop(pick(secondSelector));
}
