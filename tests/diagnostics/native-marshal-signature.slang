//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target host-cpp -entry main -stage compute

// A struct that conforms to `__INativeMarshal` crosses a native boundary where the call
// converts it: as an input parameter that is passed by value, and in a call of native code also
// as the result and as an `out`, `inout` or `__constref` parameter. Code that native code
// calls, which is a `[DllExport]` function or a `[COM]` interface method implemented in Slang,
// cannot give native code a result or a by-reference parameter of the struct type, because the
// native value can point into a value that is released when the function returns. A `ref`
// parameter of the struct type is rejected everywhere. A field of the struct type is
// converted nowhere, so native code would get the bytes of the struct, which mean nothing to
// it. The `NativeType` of the struct is what native code sees, so it has to be a type that
// native code can use. `native-marshal-interface.slang` and `native-marshal-by-reference.slang`
// cover the accepted forms.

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
// CHECK-DAG: 'exportOutCelsius' cannot use 'Celsius' as a by-reference parameter;
[DllExport]
export void exportOutCelsius(out Celsius temperature)
{
    temperature = Celsius.fromNativeValue(215);
}

// A call of native code converts its result and its by-reference parameter, so the native type
// is what has to be valid there too.
//
// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importTitleResult' cannot use 'string' as a result;
[DllImport("native", "importTitleResult")]
Title importTitleResult();

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importOutTitle' cannot use 'string' as a by-reference parameter;
[DllImport("native", "importOutTitle")]
void importOutTitle(out Title title);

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

// A `ref` parameter is the variable of the caller itself, and a conversion gives native code a
// copy, so the struct is rejected there: in the declaration of an import, and at the call of a
// method of a `[COM]` interface, which can have no implementation in Slang code to report.
//
// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importRefCelsius' cannot use 'Celsius' as a 'ref' parameter;
[DllImport("native", "importRefCelsius")]
void importRefCelsius(__ref Celsius temperature);

[COM("3B7E9C52-6A14-4D80-B3F7-2C5A8E1D9046")]
interface IGauge
{
    void adjust(__ref Celsius temperature);
}

[DllImport("native", "importGauge")]
IGauge importGauge();

export __extern_cpp int main()
{
    Celsius temperature = Celsius.fromNativeValue(215);
    importRefCelsius(temperature);
    // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'IGauge.adjust' cannot use 'Celsius' as a 'ref' parameter;
    importGauge().adjust(temperature);
    Title title = importTitleResult();
    importOutTitle(title);
    Reading reading = { temperature, 1 };
    importReading(reading);
    Celsius temperatures[2] = { temperature, temperature };
    importCelsiusArray(temperatures);
    importTitle(Title.fromNativeValue("title"));
    importThermometer(new Thermometer());
    return 0;
}
