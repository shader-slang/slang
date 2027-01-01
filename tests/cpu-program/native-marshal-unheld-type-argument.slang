//TEST:EXECUTABLE(filecheck=CHECK):
//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry main -dump-ir-after generateDllExportFuncs

// Checks that a native signature looks at the values that a parameter holds, and not at a type
// that a struct names only as a type argument. The base and the fields of a struct are all
// that a value of it holds. `Marked<Celsius>` is therefore plain data although `Celsius`
// conforms to `__INativeMarshal`, and `Chain<int>` is one `int` although the type of its field
// names a larger `Chain`, whose field names a still larger one, without end.
//
// `native-marshal-signature.slang` covers the types that hold a value of a converted type, and
// `native-marshal-type-nesting-budget.slang` a type whose values point to ever larger types.

// A temperature that native code sees as a whole number of tenths of a degree.
struct Celsius : __INativeMarshal
{
    float degrees;

    typealias NativeType = int;
    typealias NativeOwner = Celsius;
    Celsius getNativeOwner() { return this; }
    static int getNativeValue(Celsius owner) { return int(owner.degrees * 10.0f); }
    static Celsius fromNativeValue(int nativeValue)
    {
        Celsius result;
        result.degrees = float(nativeValue) / 10.0f;
        return result;
    }
}

// A number with a type argument that no field uses, so a value is one `int`.
struct Marked<T>
{
    int number;
}

// A struct whose field is a `Marked` of a larger `Chain`. No value of the larger `Chain`
// exists, so the types that a `Chain<int>` holds are finitely many.
struct Chain<T>
{
    Marked<Chain<Chain<T>>> marked;
}

// No signature below holds a `Celsius`, so none names the conformance of `Celsius`.
//
// IR-NOT: NativeMarshalWitnessDecoration

// Native code that receives a `Marked<Celsius>` as the `int` that it is.
[DllExport]
export int nativeNumberOfMarked(Marked<Celsius> marked)
{
    return marked.number;
}

// IR: [dllImport("", "nativeNumberOfMarked")]
// IR-NOT: NativeMarshalWitnessDecoration
[DllImport("", "nativeNumberOfMarked")]
int numberOfMarked(Marked<Celsius> marked);

// Native code that receives a `Chain<int>` as the `int` that it is.
[DllExport]
export int nativeNumberOfChain(Chain<int> chain)
{
    return chain.marked.number;
}

// IR: [dllImport("", "nativeNumberOfChain")]
// IR-NOT: NativeMarshalWitnessDecoration
[DllImport("", "nativeNumberOfChain")]
int numberOfChain(Chain<int> chain);

export __extern_cpp int main()
{
    Marked<Celsius> marked;
    marked.number = 7;

    // CHECK: 7
    printf("%d\n", numberOfMarked(marked));

    Chain<int> chain;
    chain.marked.number = 9;

    // CHECK-NEXT: 9
    printf("%d\n", numberOfChain(chain));
    return 0;
}
