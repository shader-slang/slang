//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// A generic argument list has an expansion of a value pack after an argument that is not a
// pack. The pack that the struct receives has one element more than the pack that is
// expanded, and `countof` gives that number for the type of a field and as a value.

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `countof(D)`. `weightedSum` reads the last
// element of `data` and so needs a pack that is not empty.
struct Dims<let each D : int>
{
    int scale;
    int data[countof(D)];

    // Returns the number of dimensions.
    int count() { return countof(D); }

    // Returns the sum of the dimensions times `scale`, plus the last element of `data`.
    int weightedSum()
    {
        int s = 0;
        expand (s += each D);
        return s * scale + data[countof(D) - 1];
    }
}

// Returns a `Dims` whose dimensions are `A` followed by those of `B`, each one larger, with
// the given `scale` and a `data` that counts up from 0.
Dims<A, expand (each B) + 1> prepend<let A : int, let each B : int>(int scale)
{
    Dims<A, expand (each B) + 1> result;
    result.scale = scale;
    for (int i = 0; i < countof(B) + 1; i++)
        result.data[i] = i;
    return result;
}

// Returns the weighted sum of a `Dims` whose type is spelled the way `prepend` spells its
// result.
int take<let A : int, let each B : int>(Dims<A, expand (each B) + 1> d)
{
    return d.weightedSum();
}

// Returns the weighted sum of a `Dims` whose dimensions are written out; `prepend<7, 1, 2>`
// returns this type.
int takeThree(Dims<7, 2, 3> d)
{
    return d.weightedSum();
}

// Writes to `outputBuffer` the number of dimensions of the result of `prepend<7, 1, 2>`, and
// its weighted sum as seen by a function that spells the type with the expansion and by one
// that spells it with the dimensions written out.
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int scale = int(tid.x) + 2;

    // CHECK: 3
    outputBuffer[0] = prepend<7, 1, 2>(scale).count();

    // (7 + 2 + 3) * 2 + 2
    // CHECK: 26
    outputBuffer[1] = take<7, 1, 2>(prepend<7, 1, 2>(scale));

    // CHECK: 26
    outputBuffer[2] = takeThree(prepend<7, 1, 2>(scale));
}
