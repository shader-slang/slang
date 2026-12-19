//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK):-output-using-type -Xslang -experimental-feature
//TEST:COMPARE_COMPUTE(targets=all-dx11-wgpu, filecheck-buffer=WIDE):-output-using-type -Xslang... -experimental-feature -DWIDE_KEYS -X.
//TEST:SIMPLE(filecheck=WGSL):-target wgsl -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(filecheck=SPIRV):-target spirv -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(filecheck=GLSL):-target glsl -stage compute -entry computeMain -experimental-feature
//TEST:SIMPLE(filecheck=METAL):-target metal -stage compute -entry computeMain -experimental-feature

// `IHashable`, `combineHash`, the conformances of the builtin value types and the methods that
// the compiler provides for a struct need no heap, so device code can use them, unlike the
// containers of the module. The test runs them on every target and stores `1` for a pair of
// values that are identical and `0` for a pair that are not.
//
// A hash code has 32 bits, and the hash code of a value of at most 32 bits is computed without
// a 64-bit integer: WGSL and Direct3D 11 have none, and on Vulkan and Direct3D 12 a 64-bit
// integer makes the program depend on an optional feature of the device. The lines that
// compile to text check this. `WIDE_KEYS` selects keys of 64-bit integer types, on the targets
// that have them.

import slang.collections;

//TEST_INPUT:ubuffer(data=[0 1 2 3 0x80000000], stride=4):name=inputBuffer
RWStructuredBuffer<uint> inputBuffer;

//TEST_INPUT:ubuffer(data=[9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9 9], stride=4):out,name=outputBuffer
RWStructuredBuffer<int> outputBuffer;

/// An enum whose values are 32-bit integers.
enum Kind
{
    Solid,
    Liquid,
}

#ifdef WIDE_KEYS
/// An enum whose values are 64-bit integers. Its two cases differ only above the low 32 bits.
enum Wide : uint64_t
{
    Low = 1,
    High = 0x100000001ULL,
}
#endif

/// A struct for which the compiler provides both methods of `IHashable`.
struct Cell : IHashable
{
    int x;
    float weight;
    int2 position;
    Kind kind;
    Optional<int> owner;
}

/// A generic struct for which the compiler provides both methods of `IHashable`.
struct Pair<T : IHashable> : IHashable
{
    T first;
    T second;
}

/// A struct that declares both methods of `IHashable`, and ignores `note` in both.
struct Tagged : IHashable
{
    int id;
    int note;
    HashCode getHashCode() { return id.getHashCode(); }
    bool isIdenticalTo(Tagged other) { return id == other.id; }
}

/// Return 1 when `a` and `b` are identical and 0 when they are not. A negative result reports
/// a conformance that breaks a rule of `IHashable`: -1 when `isIdenticalTo` is not symmetric,
/// and -2 when two identical values have different hash codes.
int compare<K : IHashable>(K a, K b)
{
    let identical = a.isIdenticalTo(b);
    if (identical != b.isIdenticalTo(a))
        return -1;
    if (identical && a.getHashCode() != b.getHashCode())
        return -2;
    return int(identical);
}

/// Return whether the hash codes of `a` and `b` differ.
int hashCodesDiffer<K : IHashable>(K a, K b)
{
    return int(a.getHashCode() != b.getHashCode());
}

/// Return how many of the integers `first` to `first + 7` have a hash code that none of the
/// integers before it in that range has.
int countDistinctHashCodes(int first)
{
    int count = 0;
    for (int i = 0; i < 8; i++)
    {
        bool isNew = true;
        for (int j = 0; j < i; j++)
        {
            if ((first + i).getHashCode() == (first + j).getHashCode())
                isNew = false;
        }
        if (isNew)
            count++;
    }
    return count;
}

// WGSL-NOT: {{[iu]64}}
// WGSL: fn computeMain
// WGSL-NOT: {{[iu]64}}

// SPIRV-NOT: OpCapability Int64
// SPIRV: OpEntryPoint GLCompute %computeMain "main"
// SPIRV-NOT: OpTypeInt 64

// HLSL-NOT: int64_t
// HLSL: void computeMain(
// HLSL-NOT: int64_t

// GLSL-NOT: int64
// GLSL: void main(
// GLSL-NOT: int64

// METAL-NOT: {{[^a-z]u?long[^a-z]}}
// METAL: computeMain
// METAL-NOT: {{[^a-z]u?long[^a-z]}}

[numthreads(1, 1, 1)]
void computeMain()
{
    // The values come from a buffer, so that no compiler computes a hash code ahead of time.
    let zero = int(inputBuffer[0]);
    let one = int(inputBuffer[1]);
    let two = int(inputBuffer[2]);
    let three = int(inputBuffer[3]);

#ifdef WIDE_KEYS
    let wide = int64_t(one) << 40;
    // WIDE: {{^}}1{{$}}
    outputBuffer[0] = compare(wide, int64_t(1) << 40);
    // WIDE-NEXT: {{^}}0{{$}}
    outputBuffer[1] = compare(wide, int64_t(1) << 41);
    // WIDE-NEXT: {{^}}0{{$}}
    outputBuffer[2] = compare(wide + 1, wide + 2);
    // WIDE-NEXT: {{^}}1{{$}}
    outputBuffer[3] = compare(uint64_t(wide) + 3, (uint64_t(1) << 40) + uint64_t(three));
    // WIDE-NEXT: {{^}}1{{$}}
    outputBuffer[4] = compare(Wide(uint64_t(wide >> 8) + 1), Wide.High);
    // WIDE-NEXT: {{^}}0{{$}}
    outputBuffer[5] = compare(Wide(uint64_t(one)), Wide.High);

    // Two keys that differ only above the low 32 bits get different hash codes, so the high
    // half of a 64-bit key takes part in its hash code.
    // WIDE-NEXT: {{^}}1{{$}}
    outputBuffer[6] = hashCodesDiffer(wide + 5, int64_t(5));
    // WIDE-NEXT: {{^}}1{{$}}
    outputBuffer[7] = hashCodesDiffer(Wide(uint64_t(one)), Wide.High);
#else
    // CHECK: {{^}}1{{$}}
    outputBuffer[0] = compare(three, 3);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[1] = compare(three, 2);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[2] = compare(uint(three), 3u);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[3] = compare(three == 3, true);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[4] = compare(three == 3, false);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[5] = compare(float(three), 3.0f);

    // `0.0` and `-0.0` are equal and not identical.
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[6] = compare(bit_cast<float>(inputBuffer[0]), bit_cast<float>(inputBuffer[4]));

    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[7] = compare(Kind(one), Kind.Liquid);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[8] = compare(Kind(one), Kind.Solid);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[9] = compare(int3(1, 2, three), int3(1, 2, 3));
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[10] = compare(int2(one, two), int2(2, 1));
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[11] = compare(float2x2(1, 2, float(three), 4), float2x2(1, 2, 3, 4));

    int a[3] = { 1, 2, three };
    int b[3] = { 1, 2, 3 };
    int c[3] = { 1, 3, 2 };
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[12] = compare(a, b);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[13] = compare(a, c);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[14] = compare(makeTuple(one, 2.0f, true), makeTuple(1, 2.0f, true));
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[15] = compare(makeTuple(one, 2.0f, true), makeTuple(1, 2.0f, false));

    Optional<int> absent = none;
    Optional<int> present = three;
    Optional<int> same = 3;
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[16] = compare(absent, absent);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[17] = compare(present, same);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[18] = compare(absent, present);

    Cell cell = { one, 0.5, int2(1, 2), Kind.Solid, none };
    Cell sameCell = { 1, 0.5, int2(1, 2), Kind.Solid, none };
    Cell otherCell = { 1, 0.5, int2(1, 2), Kind.Solid, 3 };
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[19] = compare(cell, sameCell);
    // CHECK-NEXT: {{^}}0{{$}}
    outputBuffer[20] = compare(cell, otherCell);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[21] = compare(Pair<Cell>(cell, otherCell), Pair<Cell>(sameCell, otherCell));
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[22] = compare(Tagged(one, 10), Tagged(1, 20));

    // The hash codes spread: eight integers in a row get eight hash codes, and `combineHash`
    // depends on the order of its arguments.
    // CHECK-NEXT: {{^}}8{{$}}
    outputBuffer[23] = countDistinctHashCodes(zero);
    // CHECK-NEXT: {{^}}1{{$}}
    outputBuffer[24] = int(combineHash(HashCode(one), HashCode(two)) != combineHash(HashCode(two), HashCode(one)));
#endif
}
