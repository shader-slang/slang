//TEST:SIMPLE(filecheck=CHECK): -target cpp -whole-program -line-directive-mode none

// For `-target cpp`, the passes that marshal native calls run with other settings than for a
// host target: the target counts no references, so `lowerComInterfaces` rewrites a `[COM]`
// interface to a raw pointer, and a call marks no owner as in use (see
// `NativeCallMarshallingContext::pinsConvertedArguments`). The conversions of a call are the
// same: the result and a by-reference parameter of a type that conforms to `__INativeMarshal`
// cross as the native type and as the address of a variable of it.
// `native-marshal-by-reference-ir.slang` checks the same for a host target.
//
// The target has no `String`, so the test converts a struct.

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

// CHECK: virtual SLANG_NO_THROW void SLANG_MCALL read(int32_t * {{[_a-zA-Z0-9]+}}) = 0;
// CHECK-NEXT: virtual SLANG_NO_THROW void SLANG_MCALL warm(int32_t * {{[_a-zA-Z0-9]+}}) = 0;
// CHECK-NEXT: virtual SLANG_NO_THROW int32_t SLANG_MCALL compare(int32_t * {{[_a-zA-Z0-9]+}}) = 0;
// CHECK-NEXT: virtual SLANG_NO_THROW int32_t SLANG_MCALL lowest() = 0;
[COM("0E5B7C93-41A6-4D28-9F3E-7B6A1C08D5F2")]
interface IThermometer
{
    void read(out Celsius temperature);
    void warm(inout Celsius temperature);
    int compare(__constref Celsius temperature);
    Celsius lowest();
}

// The variable of an `out` parameter starts with the default native value, and that of an
// `inout` or a `__constref` parameter with the native value of the argument. The call makes a
// struct of the variable when the method has returned, except for a `__constref` parameter,
// which native code only reads.
//
// CHECK: float readWarmed{{[_0-9]*}}(IThermometer{{[_0-9]*}}* thermometer{{[_0-9]*}})
// CHECK: int32_t [[READ:[_a-zA-Z0-9]+]] = int(0);
// CHECK-NEXT: thermometer{{[_0-9]*}}->read(&[[READ]]);
// CHECK-NEXT: Celsius{{[_0-9]*}} {{.*}} = Celsius_fromNativeValue{{[_0-9]*}}([[READ]]);
// CHECK: int32_t [[TENTHS:[_a-zA-Z0-9]+]] = Celsius_getNativeValue{{[_0-9]*}}(
// CHECK-NEXT: int32_t [[WARMED:[_a-zA-Z0-9]+]] = [[TENTHS]];
// CHECK-NEXT: thermometer{{[_0-9]*}}->warm(&[[WARMED]]);
// CHECK-NEXT: Celsius{{[_0-9]*}} {{.*}} = Celsius_fromNativeValue{{[_0-9]*}}([[WARMED]]);
// CHECK: = thermometer{{[_0-9]*}}->compare(&[[COMPARED:[_a-zA-Z0-9]+]]);
// CHECK-NOT: Celsius_fromNativeValue{{[_0-9]*}}([[COMPARED]])
// CHECK: int32_t [[LOWEST:[_a-zA-Z0-9]+]] = thermometer{{[_0-9]*}}->lowest();
// CHECK-NEXT: Celsius_fromNativeValue{{[_0-9]*}}([[LOWEST]])
[DllExport]
export float readWarmed(IThermometer thermometer)
{
    Celsius temperature;
    thermometer.read(temperature);
    thermometer.warm(temperature);
    int order = thermometer.compare(temperature);
    return temperature.degrees + thermometer.lowest().degrees + float(order);
}
