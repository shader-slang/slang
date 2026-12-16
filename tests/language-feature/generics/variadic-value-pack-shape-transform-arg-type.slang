//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// A generic function spells its result type with a transform of a shape pack, and the caller
// passes the result to a function that spells the same type with the pack written out. The
// struct has a field whose type depends on `D`, so that each distinct argument pack that
// reaches specialization gives a struct type of its own in the target code, and the call
// compiles only if both functions name one struct.

//TEST_INPUT:ubuffer(data=[0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `D`. `weightedSum` reads the dimensions
// as the digits of a number, so that their order shows in the result, and reads the last
// element of `data`, so it needs a pack that is not empty.
struct Dims<let each D : int>
{
    int scale;
    int data[countof(D)];

    int weightedSum()
    {
        int s = 0;
        expand (s = s * 10 + each D);
        return s * scale + data[countof(D) - 1];
    }
}

// Returns `d` as a `Dims` whose first two dimensions are swapped. Only the dimensions in the
// type change: `scale` and `data` are copied as they are. `D` needs at least two dimensions.
Dims<__shapeSwap(D, 0, 1)> swapDims<let each D : int>(Dims<D> d)
{
    Dims<__shapeSwap(D, 0, 1)> result;
    result.scale = d.scale;
    for (int i = 0; i < countof(D); i++)
        result.data[i] = d.data[i];
    return result;
}

// Returns the weighted sum of a `Dims` whose type has the swapped dimensions written out.
int take(Dims<3, 2> d)
{
    return d.weightedSum();
}

[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    Dims<2, 3> d;
    d.scale = int(tid.x) + 2;
    d.data[0] = 5;
    d.data[1] = 7;

    // 32 * 2 + 7
    // CHECK: 71
    outputBuffer[0] = take(swapDims(d));
}
