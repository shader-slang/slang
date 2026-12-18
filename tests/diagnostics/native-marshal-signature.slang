//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target host-cpp -entry main -stage compute

// A value of a type that conforms to `__INativeMarshal` crosses a native boundary only as an
// input parameter that is passed by value, where the call converts it. A result and a parameter
// that is passed by reference have no conversion in a `[DllImport]` or `[DllExport]` signature
// or in a `[COM]` interface method implemented in Slang, and the bytes of the value are not
// its native form. The `NativeType` of the type is what native code sees, so it has to be a
// type that native code can use. A parameter of an interface type is not converted either,
// because the conformance of the object that it holds is known only when the program runs.
// `native-marshal-interface.slang` covers the accepted forms.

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

// A struct whose native type is a `String`, which native code cannot use.
struct Title : __INativeMarshal
{
    int id;

    typealias NativeType = String;
    typealias NativeOwner = Title;
    Title getNativeOwner() { return this; }
    static String getNativeValue(Title owner) { return "title"; }
    static Title fromNativeValue(String nativeValue)
    {
        Title result;
        result.id = nativeValue.length;
        return result;
    }
}

// An interface whose conforming types all conform to `__INativeMarshal`.
interface IMarshalled : __INativeMarshal
{
}

struct Kelvin : IMarshalled
{
    float degrees;

    typealias NativeType = int;
    typealias NativeOwner = Kelvin;
    Kelvin getNativeOwner() { return this; }
    static int getNativeValue(Kelvin owner) { return int(owner.degrees); }
    static Kelvin fromNativeValue(int nativeValue)
    {
        Kelvin result;
        result.degrees = float(nativeValue);
        return result;
    }
}

[COM("9D4E6B1A-2C83-47F5-A0B9-5E7C1D3F8A62")]
interface IThermometer
{
    Celsius read();
}

class Thermometer : IThermometer
{
    // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'Thermometer.read' cannot use 'Celsius' as a result;
    Celsius read()
    {
        return Celsius.fromNativeValue(215);
    }
}

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'exportCelsius' cannot use 'Celsius' as a result;
[DllExport]
export Celsius exportCelsius()
{
    return Celsius.fromNativeValue(215);
}

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsius' cannot use 'Celsius' as a result;
[DllImport("native", "importCelsius")]
Celsius importCelsius();

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importOutCelsius' cannot use 'Celsius' as a by-reference parameter;
[DllImport("native", "importOutCelsius")]
void importOutCelsius(out Celsius temperature);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importTitle' cannot use 'string' as a parameter;
[DllImport("native", "importTitle")]
void importTitle(Title title);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importMarshalled' cannot use 'IMarshalled' as a parameter;
[DllImport("native", "importMarshalled")]
void importMarshalled(IMarshalled value);

[DllImport("native", "importThermometer")]
void importThermometer(IThermometer thermometer);

export __extern_cpp int main()
{
    Celsius temperature = importCelsius();
    importOutCelsius(temperature);
    importTitle(Title.fromNativeValue("title"));
    Kelvin kelvin = Kelvin.fromNativeValue(3);
    importMarshalled(kelvin);
    importThermometer(new Thermometer());
    return 0;
}
