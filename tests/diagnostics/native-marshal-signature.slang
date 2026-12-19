//TEST:SIMPLE(filecheck=CHECK,exit-code=2): -target host-cpp -entry main -stage compute

// A value of a type that conforms to `__INativeMarshal` crosses a native boundary where the call
// converts it: as an input parameter that is passed by value, and in a call of native code also
// as the result and as an `out`, `inout` or `__constref` parameter. Code that native code
// calls, which is a `[DllExport]` function or a `[COM]` interface method implemented in Slang,
// cannot give native code a result or a by-reference parameter of such a type, because the
// native value can point into a value that is released when the function returns. A `ref`
// parameter of such a type is rejected everywhere. The bytes of the value are not its native
// form, so a type that holds such a value, in a field, in an element of an array or a tuple,
// or behind a pointer, is no plain data. The `NativeType` of the type is what native code
// sees, so it has to be a type that native code can use. A parameter of an interface type is
// not converted either, because the conformance of the object that it holds is known only when
// the program runs. `native-marshal-interface.slang` and `native-marshal-by-reference.slang`
// cover the accepted forms.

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

// A struct that holds a `Celsius` and is plain data otherwise.
struct Reading
{
    Celsius temperature;
    int id;
}

// A struct that holds a `Celsius` through the struct that it inherits from.
struct TimedReading : Reading
{
    int time;
}

// A generic struct, which holds two `Celsius` values as `Pair<Celsius>`.
struct Pair<T>
{
    T first;
    T second;
}

// A struct whose native type holds a `Celsius`.
struct Sample : __INativeMarshal
{
    int id;

    typealias NativeType = Reading;
    typealias NativeOwner = Sample;
    Sample getNativeOwner() { return this; }
    static Reading getNativeValue(Sample owner)
    {
        Reading result;
        result.temperature = Celsius.fromNativeValue(0);
        result.id = owner.id;
        return result;
    }
    static Sample fromNativeValue(Reading nativeValue)
    {
        Sample result;
        result.id = nativeValue.id;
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

// The getter of a property is a method of the interface, whose result is the property. The
// interface has no other method, so the getter is what makes it name the conformance.
[COM("2F7B0C5D-8E41-4A96-B3D8-C9E5F1A07B24")]
interface IRecorder
{
    property Celsius lowest { get; }
}

class Recorder : IRecorder
{
    property Celsius lowest
    {
        // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
        // CHECK-DAG: 'Recorder.lowest.get' cannot use 'Celsius' as a result;
        get { return Celsius.fromNativeValue(-400); }
    }
}

// A method that Slang code implements takes a parameter that is passed by reference as the
// address of a `Celsius`, where native code passes the address of the native value.
[COM("6B3E9F02-7A54-4C18-9D61-E0A2B8C4F573")]
interface ICalibrator
{
    void calibrate(inout Celsius temperature);
}

class Calibrator : ICalibrator
{
    // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'Calibrator.calibrate' cannot use 'Celsius' as a by-reference parameter;
    void calibrate(inout Celsius temperature)
    {
        temperature.degrees = temperature.degrees + 1.0f;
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
// CHECK-DAG: 'importTitleResult' cannot use 'string' as a native type of a result;
[DllImport("native", "importTitleResult")]
Title importTitleResult();

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importOutTitle' cannot use 'string' as a native type of a by-reference parameter;
[DllImport("native", "importOutTitle")]
void importOutTitle(out Title title);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importReading' cannot use 'Reading' as a parameter;
[DllImport("native", "importReading")]
void importReading(Reading reading);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importTimedReading' cannot use 'TimedReading' as a parameter;
[DllImport("native", "importTimedReading")]
void importTimedReading(TimedReading reading);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsiusArray' cannot use 'array<Celsius,2>' as a parameter;
[DllImport("native", "importCelsiusArray")]
void importCelsiusArray(Celsius temperatures[2]);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsiusPointer' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importCelsiusPointer")]
void importCelsiusPointer(Ptr<Celsius> temperature);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsiusTuple' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importCelsiusTuple")]
void importCelsiusTuple(Tuple<Celsius, int> labelled);

// An `Optional` has no field for its value, and holds a `Celsius` all the same.
//
// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importOptionalCelsius' cannot use '{{.*}}' as a parameter;
[DllImport("native", "importOptionalCelsius")]
void importOptionalCelsius(Optional<Celsius> temperature);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importCelsiusPair' cannot use 'Pair' as a parameter;
[DllImport("native", "importCelsiusPair")]
void importCelsiusPair(Pair<Celsius> range);

// The native type of a `Sample` is a `Reading`, which is what the signature cannot use.
//
// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importSample' cannot use 'Reading' as a native type of a parameter;
[DllImport("native", "importSample")]
void importSample(Sample sample);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importTitle' cannot use 'string' as a native type of a parameter;
[DllImport("native", "importTitle")]
void importTitle(Title title);

// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importMarshalled' cannot use 'IMarshalled' as a parameter;
[DllImport("native", "importMarshalled")]
void importMarshalled(IMarshalled value);

[DllImport("native", "importThermometer")]
void importThermometer(IThermometer thermometer);

[DllImport("native", "importRecorder")]
void importRecorder(IRecorder recorder);

[DllImport("native", "importCalibrator")]
void importCalibrator(ICalibrator calibrator);

// A `ref` parameter is the variable of the caller itself, and a conversion gives native code a
// copy, so the type is rejected there: in the declaration of an import, and in the declaration
// of a method of a `[COM]` interface (`com-method-declaration-signature.slang` covers the other
// positions of such a method).
//
// CHECK-DAG: native-marshal-signature.slang:[[# @LINE+3]]:
// CHECK-DAG: 'importRefCelsius' cannot use 'Celsius' as a 'ref' parameter;
[DllImport("native", "importRefCelsius")]
void importRefCelsius(__ref Celsius temperature);

[COM("3B7E9C52-6A14-4D80-B3F7-2C5A8E1D9046")]
interface IGauge
{
    // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'IGauge.adjust' cannot use 'Celsius' as a 'ref' parameter;
    void adjust(__ref Celsius temperature);

    // The program does not call this method, and its declaration is reported.
    //
    // CHECK-DAG: native-marshal-signature.slang:[[# @LINE+2]]:
    // CHECK-DAG: 'IGauge.record' cannot use 'Reading' as a parameter;
    void record(Reading reading);
}

[DllImport("native", "importGauge")]
IGauge importGauge();

export __extern_cpp int main()
{
    Celsius temperature = Celsius.fromNativeValue(215);
    importRefCelsius(temperature);
    importGauge().adjust(temperature);
    Title title = importTitleResult();
    importOutTitle(title);
    Reading reading;
    reading.temperature = temperature;
    reading.id = 7;
    importReading(reading);
    TimedReading timedReading;
    timedReading.temperature = temperature;
    timedReading.id = 7;
    timedReading.time = 9;
    importTimedReading(timedReading);
    Celsius temperatures[2] = { temperature, temperature };
    importCelsiusArray(temperatures);
    importCelsiusPointer(nullptr);
    importCelsiusTuple(makeTuple(temperature, 7));
    Optional<Celsius> optionalTemperature = temperature;
    importOptionalCelsius(optionalTemperature);
    Pair<Celsius> range;
    range.first = temperature;
    range.second = temperature;
    importCelsiusPair(range);
    Sample sample;
    sample.id = 7;
    importSample(sample);
    importTitle(Title.fromNativeValue("title"));
    Kelvin kelvin = Kelvin.fromNativeValue(3);
    importMarshalled(kelvin);
    importThermometer(new Thermometer());
    importRecorder(new Recorder());
    importCalibrator(new Calibrator());
    return 0;
}
