//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after generateDllExportFuncs
//TEST:SIMPLE(filecheck=LATE):-target host-cpp -stage compute -entry computeMain -dump-ir-after removeNativeMarshalDecorations
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -line-directive-mode none
//TEST:SIMPLE(filecheck=ABSENT):-target host-cpp -stage compute -entry computeMain -line-directive-mode none

// Checks the instructions and the C++ that the compiler generates for a parameter whose type
// conforms to `__INativeMarshal`. The struct names the witness table of the conformance until
// the passes that marshal native calls have run. A native signature has the `NativeType` of the
// struct instead of the struct, a call of native code converts its argument with
// `getNativeValue` and keeps the argument alive until the call has returned, and a function
// that native code calls makes its parameter with `fromNativeValue`.
// `native-marshal-interface.slang` checks that the code runs.
//
// The declarations are in the order in which the IR lists them.

RWStructuredBuffer<int> outputBuffer;

// The struct names the witness table of its conformance, which has an entry for each of the
// three requirements.
//
// IR: witness_table [[WITNESS:%[0-9a-zA-Z_]+]]{{.*}}: witness_table_t(%{{.*}}INativeMarshal)(%Celsius)
// IR-DAG: witness_table_entry({{.*}},Int)
// IR-DAG: witness_table_entry({{.*}},%Celsius{{.*}}getNativeValue)
// IR-DAG: witness_table_entry({{.*}},%Celsius{{.*}}fromNativeValue)
// IR: [NativeMarshalWitnessDecoration([[WITNESS]])]
// IR-NEXT: struct %Celsius
//
// The struct no longer names the table once the passes have run, and the generated code has
// neither the table nor the interface. A check for the absence of a text covers the output
// between the matches around it, so the instructions are checked on both sides of the struct,
// and the generated code in a run that checks nothing else.
//
// LATE: AFTER removeNativeMarshalDecorations
// LATE-NOT: NativeMarshalWitnessDecoration
// LATE: struct %Celsius
// LATE-NOT: NativeMarshalWitnessDecoration
//
// ABSENT-NOT: INativeMarshal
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

// A method of a COM interface takes the native type.
//
// IR: interface_req_entry(%IThermometer{{.*}}show, Func(Void, {{.*}}, Int))
//
// CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL show(int32_t {{[_a-zA-Z0-9]+}}) = 0;
[COM("C4D7A2E1-5B38-4F90-8E6C-2A1D9F3B7054")]
interface IThermometer
{
    void show(Celsius temperature);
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
}

// The body that an import gets converts its parameter, and keeps the parameter alive until the
// native function has returned.
//
// IR-LABEL: nameHint("showCelsius")
// IR: func %showCelsius{{.*}}: Func(Void, %Celsius)
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= call %Celsius{{.*}}getNativeValue([[TEMPERATURE]])
// IR: call {{.*}}([[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[TEMPERATURE]])
//
// CPP-DAG: slang_bit_cast<Slang_FuncType<void, int32_t> >(
[DllImport("platform", "showTenths")]
void showCelsius(Celsius temperature);

// The call of a COM method converts its argument, and keeps the argument alive until the method
// has returned.
//
// IR-LABEL: nameHint("showThrough")
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Int{{.*}}= call %Celsius{{.*}}getNativeValue([[TEMPERATURE]])
// IR: call {{.*}}, [[NATIVE]])
// IR-NEXT: keepPinnedUntilHere([[TEMPERATURE]])
[noinline]
void showThrough(IThermometer thermometer, Celsius temperature)
{
    thermometer.show(temperature);
}

// The function that native code calls takes the native type, and makes the parameter of the
// function that the program declares.
//
// IR-LABEL: dllExport("degreesOf")
// IR: func %degreesOf{{.*}}: Func(Float, Int)
// IR: param [[TENTHS:%[0-9a-zA-Z_]+]]{{.*}}: Int
// IR: [[MADE:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}fromNativeValue([[TENTHS]])
// IR: call %degreesOf{{.*}}([[MADE]])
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
    outputBuffer[0] = int(degreesOf(temperature));
}
