//TEST:SIMPLE(filecheck=IR):-target host-cpp -stage compute -entry computeMain -dump-ir-after generateDllExportFuncs
//TEST:SIMPLE(filecheck=CPP):-target host-cpp -stage compute -entry computeMain -line-directive-mode none

// Checks the instructions and the C++ that the compiler generates for a call of native code
// whose result or by-reference parameter has a type that the call converts: a `String`, or a
// struct that conforms to `__INativeMarshal`. Native code gets the address of a variable of the
// native type in place of the address of the argument, and the call stores what it makes of
// the variable's value to the argument when the native function has returned.
// `native-marshal-by-reference.slang` checks that the code runs.
//
// The declarations are in the order in which the IR lists them.

RWStructuredBuffer<int> outputBuffer;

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

// A method of a COM interface takes the address of a value of the native type.
//
// IR: interface_req_entry(%IThermometer{{.*}}read, Func(Void, {{.*}}, OutParam(Int)))
//
// CPP-DAG: virtual SLANG_NO_THROW void SLANG_MCALL read(int32_t * {{[_a-zA-Z0-9]+}}) = 0;
[COM("0E5B7C93-41A6-4D28-9F3E-7B6A1C08D5F2")]
interface IThermometer
{
    void read(out Celsius temperature);
}

[DllImport("platform", "makeThermometer")]
IThermometer makeThermometer();

// The call of a COM method passes a variable for an `out` parameter, which starts with the
// default value of the native type, and stores the struct that it makes of the variable's value
// when the method has returned.
//
// IR-LABEL: nameHint("readThrough")
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: OutParam(%Celsius)
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(Int){{.*}}= var
// IR-NEXT: store([[NATIVE]], 0 : Int)
// IR-NEXT: call {{.*}}, [[NATIVE]])
// IR-NEXT: [[TENTHS:%[0-9a-zA-Z_]+]]{{.*}}= load([[NATIVE]])
// IR-NEXT: [[MADE:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}fromNativeValue([[TENTHS]])
// IR-NEXT: store([[TEMPERATURE]], [[MADE]])
//
// CPP: void readThrough_0(IThermometer_0* thermometer_0, Celsius_0 * temperature_0)
// CPP: int32_t [[NATIVE:[_a-zA-Z0-9]+]] = int(0);
// CPP: thermometer_0->read(&[[NATIVE]]);
// CPP: *temperature_0 = Celsius_fromNativeValue_0([[NATIVE]]);
[noinline]
void readThrough(IThermometer thermometer, out Celsius temperature)
{
    thermometer.read(temperature);
}

// The body that an import gets for an `inout` parameter of a type that conforms to
// `__INativeMarshal` converts the argument in the two steps of the interface. The native value
// can point into the memory of the owner, so the owner is what stays alive until the call has
// made a value of what the variable holds.
//
// IR-LABEL: nameHint("warm")
// IR: func %warm{{.*}}: Func(Void, BorrowInOutParam(%Celsius))
// IR: param [[TEMPERATURE:%[0-9a-zA-Z_]+]]{{.*}}: BorrowInOutParam(%Celsius)
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(Int){{.*}}= var
// IR-NEXT: [[BEFORE:%[0-9a-zA-Z_]+]]{{.*}}: %Celsius{{.*}}= load([[TEMPERATURE]])
// IR-NEXT: [[OWNER:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}getNativeOwner([[BEFORE]])
// IR-NEXT: [[TENTHS:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}getNativeValue([[OWNER]])
// IR-NEXT: store([[NATIVE]], [[TENTHS]])
// IR-NEXT: call {{.*}}([[NATIVE]])
// IR-NEXT: [[WRITTEN:%[0-9a-zA-Z_]+]]{{.*}}= load([[NATIVE]])
// IR-NEXT: [[AFTER:%[0-9a-zA-Z_]+]]{{.*}}= call %Celsius{{.*}}fromNativeValue([[WRITTEN]])
// IR-NEXT: keepPinnedUntilHere([[OWNER]])
// IR-NEXT: store([[TEMPERATURE]], [[AFTER]])
//
// CPP-DAG: slang_bit_cast<Slang_FuncType<void, int32_t *> >(
[DllImport("platform", "warmStation")]
void warm(inout Celsius temperature);

// The body that an import gets for an `inout` parameter of a `String` puts the pointer to the
// bytes of the argument into the variable. The native function can leave that pointer in the
// variable, so the argument stays alive until the call has made a string of what the variable
// holds.
//
// IR-LABEL: nameHint("rename")
// IR: func %rename{{.*}}: Func(Void, BorrowInOutParam(String))
// IR: param [[NAME:%[0-9a-zA-Z_]+]]{{.*}}: BorrowInOutParam(String)
// IR: [[NATIVE:%[0-9a-zA-Z_]+]]{{.*}}: Ptr(NativeString){{.*}}= var
// IR-NEXT: [[BEFORE:%[0-9a-zA-Z_]+]]{{.*}}: String{{.*}}= load([[NAME]])
// IR-NEXT: [[POINTER:%[0-9a-zA-Z_]+]]{{.*}}= getNativeStr([[BEFORE]])
// IR-NEXT: store([[NATIVE]], [[POINTER]])
// IR-NEXT: call {{.*}}([[NATIVE]])
// IR-NEXT: [[WRITTEN:%[0-9a-zA-Z_]+]]{{.*}}= load([[NATIVE]])
// IR-NEXT: [[AFTER:%[0-9a-zA-Z_]+]]{{.*}}: String{{.*}}= makeString([[WRITTEN]])
// IR-NEXT: keepPinnedUntilHere([[BEFORE]])
// IR-NEXT: store([[NAME]], [[AFTER]])
//
// CPP-DAG: slang_bit_cast<Slang_FuncType<void, const char* *> >(
[DllImport("platform", "renameStation")]
void rename(inout String name);

// The result of a native function can point into the bytes of an argument, as the result of a
// function that returns a part of its parameter does, so the argument stays alive until the
// call has made a string of the result.
//
// IR-LABEL: nameHint("skipSpaces")
// IR: func %skipSpaces{{.*}}: Func(String, String)
// IR: param [[TEXT:%[0-9a-zA-Z_]+]]{{.*}}: String
// IR: [[POINTER:%[0-9a-zA-Z_]+]]{{.*}}= getNativeStr([[TEXT]])
// IR-NEXT: [[RETURNED:%[0-9a-zA-Z_]+]]{{.*}}= call {{.*}}([[POINTER]])
// IR-NEXT: [[RESULT:%[0-9a-zA-Z_]+]]{{.*}}: String{{.*}}= makeString([[RETURNED]])
// IR-NEXT: keepPinnedUntilHere([[TEXT]])
// IR-NEXT: return_val([[RESULT]])
//
// CPP-DAG: slang_bit_cast<Slang_FuncType<const char*, const char*> >(
[DllImport("platform", "skipSpaces")]
String skipSpaces(String text);

[numthreads(1, 1, 1)]
void computeMain()
{
    Celsius temperature;
    readThrough(makeThermometer(), temperature);
    warm(temperature);
    String name = "station";
    rename(name);
    outputBuffer[0] = int(temperature.degrees) + skipSpaces(name).length;
}
