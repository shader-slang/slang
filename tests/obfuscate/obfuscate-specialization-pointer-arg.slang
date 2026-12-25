// Specializations of one generic get different names in obfuscated code when their arguments are
// pointer types.
//
// With `-obfuscate` a specialization has no name hint, so the emitted code names it with its
// linkage name, which is the name of the generic followed by a digest of the arguments. A pointer
// type has neither a mangled name nor a name hint. A digest of the display names of the arguments
// is therefore the same for `Wrapper<Ptr<int>>` and `Wrapper<Ptr<float>>`, and the emitted C++
// declares two structs and two functions with one name each.

//TEST:COMPARE_COMPUTE(targets=cpp, filecheck-buffer=CHECK):-compile-arg -obfuscate -output-using-type

//TEST_INPUT: set inputBuffer = ubuffer(data=[7 9], stride=4)
RWStructuredBuffer<int> inputBuffer;

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

// `value` gives the struct its type argument. `tag` gives each specialization a result that the
// test can check without a pointer to read through.
struct Wrapper<T>
{
    T value;
    int tag;
}

int tagOf<T>(Wrapper<T> wrapper)
{
    return wrapper.tag;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    Wrapper<Ptr<int>> intPointer = {};
    Wrapper<Ptr<float>> floatPointer = {};
    intPointer.tag = inputBuffer[0];
    floatPointer.tag = inputBuffer[1];

    // CHECK: 7
    outputBuffer[0] = tagOf(intPointer);
    // CHECK-NEXT: 9
    outputBuffer[1] = tagOf(floatPointer);
}
