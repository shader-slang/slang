//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// One function spells a type with an expansion of a value pack or with arithmetic on a generic
// parameter, another spells the same type with the arguments written out, and a value of that
// type goes from one to the other. The struct has a field whose type depends on `D`, so that
// each distinct argument pack that reaches specialization gives a struct type of its own in
// the target code, and the calls compile only if both spellings name one struct.

//TEST_INPUT:ubuffer(data=[0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

// A value with a compile-time pack of dimensions `D`. `data` has one element for each
// dimension, so the layout of the struct depends on `D`. `weightedSum` reads the last element
// of `data` and so needs a pack that is not empty.
struct Dims<let each D : int>
{
    int scale;
    int data[countof(D)];

    // Returns the sum of the dimensions times `scale`, plus the last element of `data`.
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

// Returns a `Dims` with the dimensions `N + 1` and `M * 2`, the given `scale`, and a `data`
// that counts up from 0.
Dims<N + 1, M * 2> grow<let N : int, let M : int>(int scale)
{
    Dims<N + 1, M * 2> result;
    result.scale = scale;
    result.data[0] = 0;
    result.data[1] = 1;
    return result;
}

// Returns the weighted sum of a `Dims` whose dimensions are written out; `shift<1, 2, 3>`
// returns this type.
int takeThree(Dims<2, 3, 4> d)
{
    return d.weightedSum();
}

// Returns the weighted sum of a `Dims` whose dimensions are written out; `grow<3, 5>` returns
// this type.
int takeTwo(Dims<4, 10> d)
{
    return d.weightedSum();
}

// Passes the result of `shift` and of `grow` to the function that names the same type with the
// dimensions written out, and writes what each of them returns to `outputBuffer`.
[numthreads(1, 1, 1)]
void computeMain(uint3 tid : SV_DispatchThreadID)
{
    int scale = int(tid.x) + 2;

    // (2 + 3 + 4) * 2 + 2
    // CHECK: 20
    outputBuffer[0] = takeThree(shift<1, 2, 3>(scale));

    // (4 + 10) * 2 + 1
    // CHECK: 29
    outputBuffer[1] = takeTwo(grow<3, 5>(scale));
}
