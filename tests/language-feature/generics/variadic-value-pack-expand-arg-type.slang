//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// Two generic functions spell the same type with an expansion of a value pack, and a value
// of that type goes from one to the other. The struct has a field whose type depends on `D`,
// so that each distinct argument pack that reaches specialization gives a struct type of its
// own in the target code, and the call compiles only if both functions name one struct.

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `D`. `weightedSum` reads the last element
// of `data` and so needs a pack that is not empty.
struct Dims<let each D : int>
{
    int scale;
    int data[countof(D)];

    int weightedSum()
    {
        int s = 0;
        expand (s += each D);
        return s * scale + data[countof(D) - 1];
    }
}

// Returns a `Dims` whose dimensions are those of `B`, each one larger, with the given `scale`
// and a `data` that counts up from 0.
Dims<expand (each B) + 1> shift<let each B : int>(int scale)
{
    Dims<expand (each B) + 1> result;
    result.scale = scale;
    for (int i = 0; i < countof(B); i++)
        result.data[i] = i;
    return result;
}

// Returns the weighted sum of a `Dims` whose type is spelled the way `shift` spells its result.
int take<let each B : int>(Dims<expand (each B) + 1> d)
{
    return d.weightedSum();
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int scale = int(tid.x) + 2;

    // (2 + 3 + 4) * 2 + 2
    // CHECK: 20
    outputBuffer[0] = take<1, 2, 3>(shift<1, 2, 3>(scale));
}
