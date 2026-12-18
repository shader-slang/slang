//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target host-cpp -entry main -stage compute

// A struct that conforms to `__INativeMarshal` crosses a native boundary only as an input
// parameter that is passed by value, where the call converts it. In every other position of a
// `[DllImport]` or `[DllExport]` signature or of a `[COM]` interface method implemented in
// Slang, native code would get the bytes of the struct, which mean nothing to it. The
// `NativeType` of the struct is what native code sees, so it has to be a type that native code
// can use. `native-marshal-interface.slang` covers the accepted form.

struct Celsius : __INativeMarshal
{
    float degrees;

    typealias NativeType = int;
    int getNativeValue() { return int(degrees * 10.0f); }
    static Celsius fromNativeValue(int nativeValue)
    {
        Celsius result;
        result.degrees = float(nativeValue) / 10.0f;
        return result;
    }
}

// A struct of plain data that holds a `Celsius`.
struct Reading
{
    Celsius temperature;
    int id;
}

// A struct whose native type is a `String`, which native code cannot use.
struct Title : __INativeMarshal
{
    int id;

    typealias NativeType = String;
    String getNativeValue() { return "title"; }
    static Title fromNativeValue(String nativeValue)
    {
        Title result;
        result.id = nativeValue.length;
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
// CHECK-DAG: 'importReading' cannot use 'Reading' as a parameter;
[DllImport("native", "importReading")]
void importReading(Reading reading);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsiusArray' cannot use 'array<Celsius,2>' as a parameter;
[DllImport("native", "importCelsiusArray")]
void importCelsiusArray(Celsius temperatures[2]);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importTitle' cannot use 'string' as a parameter;
[DllImport("native", "importTitle")]
void importTitle(Title title);

[DllImport("native", "importThermometer")]
void importThermometer(IThermometer thermometer);

export __extern_cpp int main()
{
    Celsius temperature = importCelsius();
    importOutCelsius(temperature);
    Reading reading = { temperature, 1 };
    importReading(reading);
    Celsius temperatures[2] = { temperature, temperature };
    importCelsiusArray(temperatures);
    importTitle(Title.fromNativeValue("title"));
    importThermometer(new Thermometer());
    return 0;
}
