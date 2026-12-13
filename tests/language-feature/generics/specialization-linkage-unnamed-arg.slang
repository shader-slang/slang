// Specializations of one generic get different linkage names when their arguments are types that
// have no name of their own.
//
// `Wrapper<Tuple<int, int>>` and `Wrapper<Tuple<int, int, int>>` below are two specializations of
// the generic conformance `Wrapper<T> : IValue`. The linkage name of a specialization is the name
// of the generic followed by a digest of the arguments. A tuple has neither a mangled name nor a
// name hint, and neither has the type pack that `Pack<int>` and `Pack<int, int>` pass. A digest of
// the display names of the arguments is therefore the same for the specializations in each pair.
// Their witness tables then share one sequential ID, and the compiler reports "duplicate type
// conformance sequential ID" for the `createDynamicObject` call.
//
// `Tuple<Tuple<int, int>, int>` and `Tuple<Tuple<int, int, int>>` have the same element types in
// the same order and differ only in how the elements are grouped, so the digest also has to cover
// where each tuple ends.

//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<int> outputBuffer;

[anyValueSize(16)]
interface IValue
{
    int get();
}

// `get` returns the size of `T`. The three tuples of three `int`s have the same size, so the output
// does not show which of their specializations ran; two of them that share a linkage name show up
// as the "duplicate type conformance sequential ID" error instead.
struct Wrapper<T> : IValue
{
    T value;
    int get() { return sizeof(T); }
}

// `get` depends on the number of types in the pack, which tells the specializations of `Pack`
// apart at run time.
struct Pack<each T> : IValue
{
    int get() { return 100 * countof(T); }
}

IValue make(int kind)
{
    switch (kind)
    {
    case 0:
        {
            Wrapper<Tuple<int, int>> pair = {};
            return pair;
        }
    case 1:
        {
            Wrapper<Tuple<int, int, int>> triple = {};
            return triple;
        }
    case 2:
        {
            Wrapper<Tuple<Tuple<int, int>, int>> pairAndOne = {};
            return pairAndOne;
        }
    case 3:
        {
            Wrapper<Tuple<Tuple<int, int, int>>> nestedTriple = {};
            return nestedTriple;
        }
    case 4:
        {
            Pack<int> one = {};
            return one;
        }
    default:
        {
            Pack<int, int> two = {};
            return two;
        }
    }
}

[numthreads(1, 1, 1)]
void computeMain()
{
    // CHECK: 8
    outputBuffer[0] = make(0).get();
    // CHECK-NEXT: 12
    outputBuffer[1] = make(1).get();
    // CHECK-NEXT: 12
    outputBuffer[2] = make(2).get();
    // CHECK-NEXT: 12
    outputBuffer[3] = make(3).get();
    // CHECK-NEXT: 100
    outputBuffer[4] = make(4).get();
    // CHECK-NEXT: 200
    outputBuffer[5] = make(5).get();

    // The compiler chooses the ID of each conformance, so we add up what the six IDs give. The
    // total is 344 when each ID selects a different conformance.
    int total = 0;
    for (int id = 0; id < 6; id++)
    {
        IValue value = createDynamicObject<IValue, int>(id, 0);
        total += value.get();
    }
    // CHECK-NEXT: 344
    outputBuffer[6] = total;
}
