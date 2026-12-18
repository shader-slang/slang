//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks `__INativeMarshal`: a parameter whose type is a struct that conforms to the interface
// crosses the boundary to native code as a value of the struct's `NativeType`. A call of native
// code gets the owner of the argument with `getNativeOwner`, passes the native value of the
// owner and keeps the owner alive until the call has returned, and code that native code calls
// makes its parameter with `fromNativeValue`.
//
// `native-marshal-interface-ir.slang` checks the instructions that the compiler generates, and
// `native-marshal-generic.slang` covers a generic type, an extension and an owner that holds
// more than the argument.

import slang.collections;

// Returns the number of class instances and array objects that are alive.
int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// A temperature that native code sees as a whole number of tenths of a degree.
struct Celsius : __INativeMarshal
{
    float degrees;

    __init(float degrees) { this.degrees = degrees; }

    // An initializer that takes a whole number of degrees. It has the parameter type of
    // `fromNativeValue` and another meaning, and no conversion of a native value uses it.
    __init(int wholeDegrees) { degrees = float(wholeDegrees); }

    typealias NativeType = int;

    // The native value points to no memory, so a temperature is its own owner.
    typealias NativeOwner = Celsius;
    Celsius getNativeOwner() { return this; }
    static int getNativeValue(Celsius owner) { return int(owner.degrees * 10.0f); }
    static Celsius fromNativeValue(int nativeValue) { return Celsius(float(nativeValue) / 10.0f); }
}

// A struct of plain data that holds a `Celsius`. Only a parameter whose type is `Celsius` is
// converted, so a `Reading` crosses as its bytes.
struct Reading
{
    Celsius temperature;
    int id;
}

// What native code sees of a `Reading`.
struct NativeReading
{
    float degrees;
    int id;
}

// A text that owns its bytes, which native code sees as a pointer to them.
struct Text : __INativeMarshal
{
    // The bytes of the text and a zero byte behind them.
    RuntimeArrayObject<uint8_t> bytes;

    typealias NativeType = NativeString;

    // The pointer points into the array of the text, so a text is its own owner.
    typealias NativeOwner = Text;
    Text getNativeOwner() { return this; }

    // The pointer is valid for as long as `owner` is alive, although the array is no longer
    // pinned when the function returns.
    static NativeString getNativeValue(Text owner)
    {
        let pointer = owner.bytes.pin();
        owner.bytes.unpin();
        return reinterpret<NativeString>(pointer);
    }

    // Makes a text with a copy of the bytes that `text` points to.
    __init(NativeString text)
    {
        let count = text.length;
        bytes = new RuntimeArrayObject<uint8_t>(count + 1);
        let source = reinterpret<Ptr<uint8_t>>(text);
        for (int i = 0; i < count; i++)
            bytes[i] = source[i];
    }

    static Text fromNativeValue(NativeString nativeValue) { return Text(nativeValue); }
}

// Returns a new text, so each call adds one array object until its result is released.
[noinline]
Text makeText()
{
    return Text("made");
}

// Native code that receives the native value of a `Celsius`.
[DllExport]
export int nativeTenths(int tenths)
{
    return tenths;
}

[DllImport("", "nativeTenths")]
int tenthsOf(Celsius temperature);

// A function for native code, which passes a number of tenths.
[DllExport]
export float degreesOfCelsius(Celsius temperature)
{
    return temperature.degrees;
}

[DllImport("", "degreesOfCelsius")]
float degreesOfTenths(int tenths);

// Native code that receives the native value of a `Celsius`, the bytes of a `Reading` and the
// bytes of an array of `Celsius`.
[DllExport]
export float nativeDegreeSum(int tenths, NativeReading reading, float rest[2])
{
    return float(tenths) / 10.0f + reading.degrees + rest[0] + rest[1];
}

[DllImport("", "nativeDegreeSum")]
float degreeSum(Celsius first, Reading reading, Celsius rest[2]);

// Native code that prints the bytes it is given and the live count, which shows whether the
// caller's text is alive while the function runs.
[DllExport]
export void consumeNative(NativeString text)
{
    printf("%s (live %d)\n", text, int(liveObjectCount()));
}

[DllImport("", "consumeNative")]
void consumeText(Text text);

// The same native function through an import that is inlined into its caller, so the argument
// of the native call is a temporary of that caller.
[ForceInline]
[DllImport("", "consumeNative")]
void consumeTextInlined(Text text);

// A function for native code, which passes a pointer to bytes. The parameter is a text of its
// own with a copy of the bytes.
[DllExport]
export int countBytes(Text text)
{
    printf("counting (live %d)\n", int(liveObjectCount()));
    return text.bytes.getCount() - 1;
}

[DllImport("", "countBytes")]
int countBytesOfNative(NativeString text);

// A COM interface whose methods take the two structs.
[COM("3B8E5F02-7A14-4C69-B5D0-91E2A6C47F38")]
interface IStation
{
    int report(Celsius temperature, Text site);
}

class Station : IStation
{
    int report(Celsius temperature, Text site)
    {
        printf("%.1f at %s (live %d)\n", temperature.degrees, Text.getNativeValue(site), int(liveObjectCount()));
        return site.bytes.getCount() - 1;
    }
}

// Makes a `Station`. The caller cannot tell which class implements the interface, so its calls
// go through the methods of the interface.
void makeStation(out IStation station)
{
    station = new Station();
}

// A COM interface that has a subscript and no method, so the getter of the subscript is the
// only signature of the interface that has a `Celsius`.
[COM("E6A1D4F8-3C57-4B92-A80E-6F2B9D71C345")]
interface IArchive
{
    // The number of readings above `threshold`.
    __subscript(Celsius threshold) -> int { get; }
}

class Archive : IArchive
{
    __subscript(Celsius threshold) -> int
    {
        get
        {
            printf("above %.2f\n", threshold.degrees);
            return threshold.degrees < 0.0f ? 2 : 1;
        }
    }
}

// Makes an `Archive` that its caller knows only as the interface.
void makeArchive(out IArchive archive)
{
    archive = new Archive();
}

// An import converts its argument with `getNativeOwner` and `getNativeValue`, and an export
// makes its parameter with `fromNativeValue`: 37 tenths are 3.7 degrees, where the initializer
// that takes an `int` would make 37 degrees of them. A `Celsius` in a field or in an array
// element is not converted: native code gets 2.5, 3 and 4 degrees as the `float` values that
// they are, next to the 15 tenths of the parameter.
void testPlainData()
{
    Celsius temperature = Celsius(21.5f);
    printf("%d\n", tenthsOf(temperature));
    printf("%d\n", tenthsOf(Celsius(21)));
    printf("%.1f\n", degreesOfTenths(37));

    Reading reading = { Celsius(2.5f), 7 };
    Celsius rest[2] = { Celsius(3.0f), Celsius(4.0f) };
    printf("%.1f\n", degreeSum(Celsius(1.5f), reading, rest));
}

// The temporary text stays alive until the native function has returned, because the pointer
// that the function receives points into the text's array.
void testImport()
{
    consumeText(makeText());
    printf("after the call: live %d\n", int(liveObjectCount()));
    consumeTextInlined(makeText());
    printf("after the inlined call: live %d\n", int(liveObjectCount()));
}

// The text that an export makes of the pointer is released when the export returns.
void testExport()
{
    printf("%d\n", countBytesOfNative("native"));
}

// A call of a COM method passes the native values, and the method makes its own parameters of
// them, so the station and both texts are alive while the method runs. The getter of a
// subscript is such a method: it gets the 12 tenths that 1.27 degrees cross as.
void testCom()
{
    IStation station;
    makeStation(station);
    int count = station.report(Celsius(-4.5f), makeText());
    printf("%d\n", count);

    IArchive archive;
    makeArchive(archive);
    printf("%d\n", archive[Celsius(1.27f)]);
}

export __extern_cpp int main()
{
    // CHECK: 215
    // CHECK-NEXT: 210
    // CHECK-NEXT: 3.7
    // CHECK-NEXT: 11.0
    // CHECK-NEXT: live 0
    testPlainData();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: made (live 1)
    // CHECK-NEXT: after the call: live 0
    // CHECK-NEXT: made (live 1)
    // CHECK-NEXT: after the inlined call: live 0
    // CHECK-NEXT: live 0
    testImport();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: counting (live 1)
    // CHECK-NEXT: 6
    // CHECK-NEXT: live 0
    testExport();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: -4.5 at made (live 3)
    // CHECK-NEXT: 4
    // CHECK-NEXT: above 1.20
    // CHECK-NEXT: 1
    // CHECK-NEXT: live 0
    testCom();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
