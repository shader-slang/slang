//TEST:SIMPLE(filecheck=CHECK):-target hlsl -entry computeMain -stage compute -line-directive-mode none -g2

// Checks that the compiler can decide which variables get debug information when the type of
// a field names its own generic struct again. A `Chain<int>` is one `int`, while the type of
// its field names `Chain<Chain<int>>` as an argument, whose field names a larger `Chain`
// again. The question whether a type can have a debug variable looks into a generic and into
// its arguments, so it reaches `Chain` a second time and has to end there. A parameter, a
// `var` and a `let` of that type each ask the question.
//
// `tests/cpu-program/native-marshal-unheld-type-argument.slang` covers the same type in a
// native signature.

// A number with a type argument that no field uses, so a value is one `int`.
struct Marked<T>
{
    int number;
}

// A struct whose field is a `Marked` of a larger `Chain`. No value of the larger `Chain`
// exists.
struct Chain<T>
{
    Marked<Chain<Chain<T>>> marked;
}

// CHECK: int numberOf{{[_0-9]*}}(
int numberOf(Chain<int> chain)
{
    return chain.marked.number;
}

RWStructuredBuffer<int> outputBuffer;

[numthreads(1, 1, 1)]
void computeMain()
{
    Chain<int> chain;
    chain.marked.number = 9;
    let copy = chain;
    outputBuffer[0] = numberOf(copy);
}
