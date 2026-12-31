//TEST:SIMPLE(filecheck=CHECK): -target cpp -whole-program -line-directive-mode none

// For `-target cpp`, the passes that marshal native calls run with other settings than for a
// host target: the target counts no references, so `lowerComInterfaces` rewrites a `[COM]`
// interface to a raw pointer, and a call marks no owner as in use (see
// `NativeCallMarshallingContext::pinsConvertedArguments`). The conversion of a parameter that
// is passed by value is the same: native code sees the `NativeType` of a struct that conforms
// to `__INativeMarshal`. `native-marshal-interface-ir.slang` checks the same for a host target.
//
// The target has no `String` and cannot load a library for a `[DllImport]`, so the test
// converts a struct in the call of a method of a `[COM]` interface and in a `[DllExport]`.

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

// CHECK: virtual SLANG_NO_THROW void SLANG_MCALL show(int32_t {{[_a-zA-Z0-9]+}}) = 0;
[COM("3C7A9E15-6B2D-4F80-A1C4-9D5E0B7F2A36")]
interface IThermometer
{
    void show(Celsius temperature);
}

// The function that the program declares takes a `Celsius`, and its call of the method passes
// the native value of the owner of its argument.
//
// CHECK: float showAndRead{{[_0-9]*}}(IThermometer{{[_0-9]*}}* thermometer{{[_0-9]*}}, Celsius{{[_0-9]*}} {{.*}}temperature{{[_0-9]*}})
// CHECK: Celsius{{[_0-9]*}} [[OWNER:[_a-zA-Z0-9]+]] = Celsius_getNativeOwner{{[_0-9]*}}(
// CHECK: int32_t [[NATIVE:[_a-zA-Z0-9]+]] = Celsius_getNativeValue{{[_0-9]*}}(
// CHECK: thermometer{{[_0-9]*}}->show([[NATIVE]]);
//
// The function that native code calls takes the native type and makes the `Celsius` of it.
//
// CHECK: float showAndRead(IThermometer{{[_0-9]*}}* {{[_a-zA-Z0-9]+}}, int32_t [[TENTHS:[_a-zA-Z0-9]+]])
// CHECK: Celsius_fromNativeValue{{[_0-9]*}}([[TENTHS]])
[DllExport]
export float showAndRead(IThermometer thermometer, Celsius temperature)
{
    thermometer.show(temperature);
    return temperature.degrees;
}
