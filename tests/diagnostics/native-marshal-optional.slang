//TEST:SIMPLE(diag=CHECK): -target host-cpp -entry main -stage compute

// An `Optional` of a type that conforms to `__INativeMarshal` cannot cross a native boundary.
// The conversion gives native code the native value of a value that is present, and the native
// type has no value that stands for `none`. An `Optional` of a class is a reference that is
// null for `none` once the program is lowered, so a signature that took one would convert a
// null reference. `native-marshal-signature.slang` covers the other forms that are rejected.

class Handle : __INativeMarshal
{
    int id;

    typealias NativeType = int;
    typealias NativeOwner = Handle;
    Handle getNativeOwner() { return this; }
    static int getNativeValue(Handle owner) { return owner.id; }
    static Handle fromNativeValue(int nativeValue)
    {
        Handle result = new Handle();
        result.id = nativeValue;
        return result;
    }
}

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

[DllImport("native", "importOptionalHandle")]
void importOptionalHandle(Optional<Handle> handle);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^ 'importOptionalHandle' cannot use 'Optional<Handle>' as a parameter
*/

// A `Conditional` that is present is the type that it holds.
[DllImport("native", "importConditionalHandle")]
void importConditionalHandle(Conditional<Optional<Handle>, true> handle);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^^^^ 'importConditionalHandle' cannot use 'Optional<Handle>' as a parameter
*/

[DllImport("native", "importOutOptionalHandle")]
void importOutOptionalHandle(out Optional<Handle> handle);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^^^^ 'importOutOptionalHandle' cannot use 'Optional<Handle>' as a by-reference parameter
*/

// A call of native code converts a `Handle` that is its result or an `inout` or `__constref`
// parameter, and an `Optional` of one in the same place is rejected like the `out` above.
[DllImport("native", "importOptionalHandleResult")]
Optional<Handle> importOptionalHandleResult();
/*CHECK:
                 ^^^^^^^^^^^^^^^^^^^^^^^^^^ E41037
                 ^^^^^^^^^^^^^^^^^^^^^^^^^^ 'importOptionalHandleResult' cannot use 'Optional<Handle>' as a result
*/

[DllImport("native", "importInOutOptionalHandle")]
void importInOutOptionalHandle(inout Optional<Handle> handle);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^^^^^^ 'importInOutOptionalHandle' cannot use 'Optional<Handle>' as a by-reference parameter
*/

[DllImport("native", "importConstRefOptionalHandle")]
void importConstRefOptionalHandle(__constref Optional<Handle> handle);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^^^^^^^^^ 'importConstRefOptionalHandle' cannot use 'Optional<Handle>' as a by-reference parameter
*/

[DllExport]
export int exportOptionalHandle(Optional<Handle> handle)
//CHECK:   ^^^^^^^^^^^^^^^^^^^^ E41037
//CHECK:   ^^^^^^^^^^^^^^^^^^^^ 'exportOptionalHandle' cannot use 'Optional<Handle>' as a parameter
{
    if (let present = handle)
        return present.id;
    return -1;
}

// An `Optional` of a struct holds the struct and a flag.
[DllImport("native", "importOptionalCelsius")]
void importOptionalCelsius(Optional<Celsius> temperature);
/*CHECK:
     ^^^^^^^^^^^^^^^^^^^^^ E41037
     ^^^^^^^^^^^^^^^^^^^^^ 'importOptionalCelsius' cannot use 'Optional<Celsius>' as a parameter
*/

[COM("7E3B5D90-C4A2-4816-9F6D-0B8E2A5C7143")]
interface IRegistry
{
    int add(Optional<Handle> handle);
//CHECK:^^^ E41037
//CHECK:^^^ 'IRegistry.add' cannot use 'Optional<Handle>' as a parameter
    Optional<Handle> first();
//CHECK:             ^^^^^ E41037
//CHECK:             ^^^^^ 'IRegistry.first' cannot use 'Optional<Handle>' as a result
}

[DllImport("native", "importRegistry")]
void importRegistry(IRegistry registry);

class Registry : IRegistry
{
    int add(Optional<Handle> handle) { return 0; }
    Optional<Handle> first() { return none; }
}

export __extern_cpp int main()
{
    Optional<Handle> handle = none;
    importOptionalHandle(handle);
    Conditional<Optional<Handle>, true> conditional = handle;
    importConditionalHandle(conditional);
    importOutOptionalHandle(handle);
    handle = importOptionalHandleResult();
    importInOutOptionalHandle(handle);
    importConstRefOptionalHandle(handle);
    Optional<Celsius> temperature = none;
    importOptionalCelsius(temperature);
    importRegistry(new Registry());
    return 0;
}
