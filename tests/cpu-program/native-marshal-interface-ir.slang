//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after generateDllExportFuncs
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -line-directive-mode none
//TEST:SIMPLE(filecheck=ABSENT):-target host-cpp -stage compute -entry computeMain -line-directive-mode none

// Checks the instructions and the C++ that the compiler generates for a parameter whose type
// conforms to `__INativeMarshal`. What declares a signature that native code sees names the
// witness table of the conformance for the passes that marshal native calls: the
// function of a `[DllImport]` or a `[DllExport]`, and a `[COM]` interface for its methods. A
// native signature has the `NativeType` of the struct instead of the struct. A call of native
// code gets the owner of its argument with `getNativeOwner`, passes the native value that
// `getNativeValue` returns for the owner, and keeps the owner alive until the call has
// returned. A function that native code calls makes its parameter with `fromNativeValue`.
// `native-marshal-interface.slang` checks that the code runs.
//
// The checks are in the order in which the IR lists what they match.

RWStructuredBuffer<int> outputBuffer;

// The generated code has neither the witness table of the conformance nor the interface. A
// check for the absence of a text covers the output between the matches around it, so a run
// that checks nothing else covers all the generated code.
//
// ABSENT-NOT: INativeMarshal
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

// A method of a COM interface takes the native type. The signatures of both methods have a
// `Celsius`, so the interface names the witness table of the conformance once. The table has
// an entry for each of the five requirements.
//
// IR: interface_req_entry(%IThermometer{{.*}}show, Func(Void, {{.*}}, Int))
// IR: witness_table [[WITNESS:%[0-9a-zA-Z_]+]]{{.*}}: witness_table_t(%{{.*}}INativeMarshal)(%Celsius)
// IR-DAG: witness_table_entry({{.*}},Int)
// IR-DAG: witness_table_entry({{.*}},%Celsius)
// IR-DAG: witness_table_entry({{.*}},%Celsius{{.*}}getNativeOwner)
// IR-DAG: witness_table_entry({{.*}},%Celsius{{.*}}getNativeValue)
// IR-DAG: witness_table_entry({{.*}},%Celsius{{.*}}fromNativeValue)
// IR: [NativeMarshalWitnessDecoration(%Celsius, [[WITNESS]])]
// IR-NEXT: [COMInterface(
//
// CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL show(int32_t {{[_a-zA-Z0-9]+}}) = 0;
[COM("C4D7A2E1-5B38-4F90-8E6C-2A1D9F3B7054")]
interface IThermometer
{
    void show(Celsius temperature);
    void showDifference(Celsius first, Celsius second);
}

// The method that native code calls through the interface makes the parameter of the method
// that the class declares.
//
// IR: func {{.*}}: Func(Void, ClassRef(%Thermometer), Int)
// IR: param [[SHOWN:%[0-9a-zA-Z_]+]]{{.*}}: Int
// IR: [[MADE:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}fromNativeValue([[SHOWN]])
// IR: call %Thermometer{{.*}}show({{.*}}, [[MADE]])
class Thermometer : IThermometer
{
    void show(Celsius temperature)
    {
        outputBuffer[1] = int(temperature.degrees);
    }

    void showDifference(Celsius first, Celsius second)
    {
        outputBuffer[2] = int(first.degrees - second.degrees);
    }
}

// An import names the witness table for its own signature. The body that it gets converts its
// parameter, and keeps the owner of the parameter alive until the native function has returned.
//
// IR: [NativeMarshalWitnessDecoration(%Celsius, [[WITNESS]])]
// IR-NEXT: [dllImport("platform", "showTenths")]
// IR-LABEL: nameHint("showCelsius")
// IR: func %showCelsius{{.*}}: Func(Void, %Celsius)
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius
// IR: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius{{.*}}= call %Celsius{{.*}}getNativeOwner([[TEMPERATURE]])
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= call %Celsius{{.*}}getNativeValue([[OWNER]])
// IR: call {{.*}}([[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[OWNER]])
//
// CPP-DAG: slang_bit_cast<Slang_FuncType<void, int32_t> >(
[DllImport("platform", "showTenths")]
void showCelsius(Celsius temperature);

// The call of a COM method converts its argument by the conformance that the interface names,
// and keeps the owner of the argument alive until the method has returned.
//
// IR-LABEL: nameHint("showThrough")
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius
// IR: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius{{.*}}= call %Celsius{{.*}}getNativeOwner([[TEMPERATURE]])
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= call %Celsius{{.*}}getNativeValue([[OWNER]])
// IR: call {{.*}}, [[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[OWNER]])
[noinline]
void showThrough(IThermometer thermometer, Celsius temperature)
{
    thermometer.show(temperature);
}

// An interface that inherits the methods of `IThermometer` and declares none that takes a
// `Celsius`, so only `IThermometer` names the witness table of the conformance.
//
// IR: interface_req_entry(%IGauge{{.*}}reading,
// IR-NOT: NativeMarshalWitnessDecoration
// IR: [COMInterface("7D1E5A932C484B6F9E0741A8C3D2F586")]
[COM("7D1E5A93-2C48-4B6F-9E07-41A8C3D2F586")]
interface IGauge : IThermometer
{
    int reading();
}

// Native code makes the gauge.
[DllImport("platform", "makeGauge")]
void makeGauge(out IGauge gauge);

// A call through `IGauge` of a method that `IThermometer` declares converts its argument by
// the conformance that `IThermometer` names.
//
// IR-LABEL: nameHint("showThroughGauge")
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius
// IR: [[METHOD:%[0-9a-zA-Z_]+]]{{.*}}: Func(Void, ComPtr(%IGauge), Int){{.*}}= lookupWitness({{.*}}, %IThermometer{{.*}}show)
// IR: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius{{.*}}= call %Celsius{{.*}}getNativeOwner([[TEMPERATURE]])
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= call %Celsius{{.*}}getNativeValue([[OWNER]])
// IR: call [[METHOD]]({{.*}}, [[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[OWNER]])
[noinline]
void showThroughGauge(IGauge gauge, Celsius temperature)
{
    gauge.show(temperature);
}

// The function that native code calls takes the native type, and makes the parameter of the
// function that the program declares, which names the witness table for its signature.
//
// IR-LABEL: dllExport("degreesOf")
// IR: func %degreesOf{{.*}}: Func(Float, Int)
// IR: param [[TENTHS:%[0-9a-zA-Z_]+]]{{.*}}: Int
// IR: [[MADE:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}fromNativeValue([[TENTHS]])
// IR: call %degreesOf{{.*}}([[MADE]])
// IR: [NativeMarshalWitnessDecoration(%Celsius, %{{[0-9a-zA-Z_]+}})]
// IR: func %degreesOf{{.*}}: Func(Float, %Celsius)
//
// CPP-DAG: float degreesOf(int32_t {{[_a-zA-Z0-9]+}})
[DllExport]
export float degreesOf(Celsius temperature)
{
    return temperature.degrees;
}

[numthreads(1, 1, 1)]
void computeMain()
{
    IThermometer thermometer = new Thermometer();
    Celsius temperature = Celsius.fromNativeValue(215);
    showCelsius(temperature);
    showThrough(thermometer, temperature);
    IGauge gauge;
    makeGauge(gauge);
    showThroughGauge(gauge, temperature);
    outputBuffer[0] = int(degreesOf(temperature));
}
