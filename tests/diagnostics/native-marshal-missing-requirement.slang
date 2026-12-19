//TEST:SIMPLE(diag=CHECK,non-exhaustive): -target host-cpp

// The compiler finds the requirements of `__INativeMarshal` by their role, and it synthesizes
// none of them: a struct that leaves one out does not conform. The note that points at the
// requirement is in the core module, so the test does not list every diagnostic.

struct Incomplete : __INativeMarshal
//CHECK:            ^^^^^^^^^^^^^^^^ type 'Incomplete' does not provide required interface member 'getNativeValue'
{
    int value;
    typealias NativeType = int;
    typealias NativeOwner = Incomplete;
    Incomplete getNativeOwner() { return this; }
    static Incomplete fromNativeValue(int nativeValue)
    {
        Incomplete result;
        result.value = nativeValue;
        return result;
    }
}
