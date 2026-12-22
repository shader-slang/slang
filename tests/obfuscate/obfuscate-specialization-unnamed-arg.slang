// Specializations of one generic get different names in obfuscated code when their arguments are
// types that have no name of their own.
//
// With `-obfuscate` a specialization has no name hint, so the emitted code names it with its
// linkage name, which is the name of the generic followed by a digest of the arguments. A tuple
// has neither a mangled name nor a name hint. A digest of the display names of the arguments is
// therefore the same for `Wrapper<Tuple<int, int>>` and `Wrapper<Tuple<int, int, int>>`, and the
// emitted code declares two structs and two functions with one name each.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-compile-arg -obfuscate -output-using-type

//TEST_INPUT: set inputBuffer = ubuffer(data=[1 2], stride=4)
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// `get` returns the size of `T`, which tells the two specializations apart at run time.
struct Wrapper<T>
{
    T value;
    int get() { return sizeof(T); }
}

int sizeOf<T>(T value)
{
    return sizeof(T);
}

[numthreads(1, 1, 1)]
void computeMain()
{
    Wrapper<Tuple<int, int>> pair = {};
    Wrapper<Tuple<int, int, int>> triple = {};
    pair.value._0 = inputBuffer[0];
    triple.value._2 = inputBuffer[1];

    // CHECK: 9
    outputBuffer[0] = pair.get() + pair.value._0;
    // CHECK-NEXT: 14
    outputBuffer[1] = triple.get() + triple.value._2;
    // CHECK-NEXT: 8
    outputBuffer[2] = sizeOf(pair.value);
    // CHECK-NEXT: 12
    outputBuffer[3] = sizeOf(triple.value);
}
