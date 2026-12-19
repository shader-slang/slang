//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks that a call of native code converts its result and its by-reference parameters when
// their type is a `String` or a struct that conforms to `__INativeMarshal`. Native code gets
// the address of a native value, and the call stores what it makes of that value to the
// argument when the native function has returned.
//
// The native code of this test is a set of `[DllExport]` functions and a class, which use the
// native types. Each `[DllImport]` declaration names one of those functions with the types of
// the managed side, as a program declares a function of a native library.
//
// `native-marshal-by-reference-ir.slang` checks the instructions that the compiler generates.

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

    typealias NativeType = int;

    // The native value points to no memory, so a temperature is its own owner.
    typealias NativeOwner = Celsius;
    Celsius getNativeOwner() { return this; }
    static int getNativeValue(Celsius owner) { return int(owner.degrees * 10.0f); }
    static Celsius fromNativeValue(int nativeValue) { return Celsius(float(nativeValue) / 10.0f); }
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

    // Makes a text with a copy of the bytes that `text` points to. A null pointer makes a text
    // without bytes.
    __init(NativeString text)
    {
        let source = reinterpret<Ptr<uint8_t>>(text);
        let count = (source == nullptr) ? 0 : text.length;
        bytes = new RuntimeArrayObject<uint8_t>(count + 1);
        for (int i = 0; i < count; i++)
            bytes[i] = source[i];
    }

    // The native value is a null pointer when it comes from an `out` parameter that the native
    // function did not write, which is the default value of the native type.
    static Text fromNativeValue(NativeString nativeValue) { return Text(nativeValue); }
}

// A pair of bounds that native code sees as a pointer to two numbers. A range holds no array,
// so its owner is an array object with a copy of the bounds, which exists for one call.
struct Range : __INativeMarshal
{
    int low;
    int high;

    __init(int low, int high)
    {
        this.low = low;
        this.high = high;
    }

    typealias NativeType = Ptr<int>;
    typealias NativeOwner = RuntimeArrayObject<int>;

    RuntimeArrayObject<int> getNativeOwner()
    {
        let owner = new RuntimeArrayObject<int>(2);
        owner[0] = low;
        owner[1] = high;
        return owner;
    }

    // The pointer is valid for as long as `owner` is alive, although the array object is no
    // longer pinned when the function returns.
    static Ptr<int> getNativeValue(RuntimeArrayObject<int> owner)
    {
        let pointer = owner.pin();
        owner.unpin();
        return pointer;
    }

    // Prints the live count, which shows whether the owner that `nativeValue` can point into is
    // alive while the call makes a range of what native code gave back.
    static Range fromNativeValue(Ptr<int> nativeValue)
    {
        printf("converting (live %d)\n", int(liveObjectCount()));
        return Range(nativeValue[0], nativeValue[1]);
    }
}

// Returns a new string, so each call adds one array object until its result is released.
[noinline]
String makeName()
{
    return "made";
}

// Native code that writes, changes, reads and returns a number of tenths.
[DllExport]
export void nativeReadTenths(out int tenths)
{
    tenths = 215;
}

[DllExport]
export void nativeWarmTenths(inout int tenths)
{
    tenths += 10;
}

[DllExport]
export int nativeDoubleTenths(__constref int tenths)
{
    return tenths * 2;
}

[DllExport]
export int nativeBoilingTenths()
{
    return 1000;
}

[DllImport("", "nativeReadTenths")]
void readCelsius(out Celsius temperature);

[DllImport("", "nativeWarmTenths")]
void warmCelsius(inout Celsius temperature);

[DllImport("", "nativeDoubleTenths")]
int doubledTenths(__constref Celsius temperature);

[DllImport("", "nativeBoilingTenths")]
Celsius boilingPoint();

// Native code that writes, replaces, keeps and returns a pointer to bytes. Each function that
// receives a pointer prints the bytes and the live count, which shows whether the string or
// the text that the pointer points into is alive while the function runs.
[DllExport]
export void nativeReadName(out NativeString name)
{
    name = "station";
}

[DllExport]
export void nativeRename(inout NativeString name)
{
    printf("renaming %s (live %d)\n", name, int(liveObjectCount()));
    name = "renamed";
}

[DllExport]
export void nativeKeepName(inout NativeString name)
{
    printf("keeping %s (live %d)\n", name, int(liveObjectCount()));
}

// Returns without writing through its parameter, as a native function that fails does.
[DllExport]
export void nativeLeaveName(NativeString* name)
{
}

// Returns its parameter, so the result points into the bytes of the caller's argument.
[DllExport]
export NativeString nativeEcho(NativeString text)
{
    return text;
}

[DllImport("", "nativeReadName")]
void readName(out String name);

[DllImport("", "nativeRename")]
void rename(inout String name);

[DllImport("", "nativeKeepName")]
void keepName(inout String name);

[DllImport("", "nativeLeaveName")]
void leaveName(out String name);

[DllImport("", "nativeEcho")]
String echo(String text);

[DllImport("", "nativeReadName")]
void readText(out Text text);

[DllImport("", "nativeRename")]
void renameText(inout Text text);

[DllImport("", "nativeEcho")]
Text echoText(Text text);

[DllImport("", "nativeLeaveName")]
void leaveText(out Text text);

// Native code that prints the bytes it is given and the live count.
[DllExport]
export void nativeShow(NativeString text)
{
    printf("%s (live %d)\n", text, int(liveObjectCount()));
}

// Prints the bytes between brackets, which shows a text without bytes.
[DllExport]
export void nativeShowBracketed(NativeString text)
{
    printf("[%s] (live %d)\n", text, int(liveObjectCount()));
}

[DllImport("", "nativeShow")]
void showText(Text text);

[DllImport("", "nativeShowBracketed")]
void showBracketedText(Text text);

// Native code that reads the bounds through the pointer and leaves the pointer in place, so
// what the call converts afterwards points into the owner of the argument.
[DllExport]
export void nativeInspectBounds(inout Ptr<int> bounds)
{
    printf("inspecting %d..%d (live %d)\n", bounds[0], bounds[1], int(liveObjectCount()));
}

[DllImport("", "nativeInspectBounds")]
void inspectRange(inout Range range);

// The error of a native function that fails.
enum StationError
{
    Offline = 1,
}

// Native code that fails without writing its parameter when the station is offline.
[DllExport]
export void nativeReadNameOrFail(bool offline, out NativeString name) throws StationError
{
    if (offline)
        throw StationError.Offline;
    name = "online";
}

[DllImport("", "nativeReadNameOrFail")]
void readNameOrFail(bool offline, out String name) throws StationError;

// A COM interface as native code declares it, and a class that stands for a native
// implementation of it.
[COM("6C1D94E7-0B52-4A3F-8E69-D27F5A80B1C4")]
interface INativeStation
{
    void readTenths(out int tenths);
    void rename(inout NativeString name);
    void readName(out NativeString name);
    NativeString getSite();
    int getRecordTenths();
    int doubleTenths(__constref int tenths);
}

class NativeStation : INativeStation
{
    void readTenths(out int tenths) { tenths = -45; }
    void rename(inout NativeString name)
    {
        printf("station renames %s (live %d)\n", name, int(liveObjectCount()));
        name = "north";
    }
    void readName(out NativeString name) { name = "south"; }
    NativeString getSite() { return "roof"; }
    int getRecordTenths() { return 385; }
    int doubleTenths(__constref int tenths) { return tenths * 2; }
}

[DllExport]
export INativeStation nativeMakeStation()
{
    return new NativeStation();
}

// The same interface with the types of the managed side. Its methods are those of
// `INativeStation` in the same order, so a call goes to the method of `NativeStation`.
[COM("6C1D94E7-0B52-4A3F-8E69-D27F5A80B1C4")]
interface IStation
{
    void read(out Celsius temperature);
    void rename(inout String name);
    void readName(out String name);
    String getSite();
    Celsius getRecord();
    int doubledTenths(__constref Celsius temperature);
}

[DllImport("", "nativeMakeStation")]
IStation makeStation();

// A struct crosses as its native value in each direction: `out` only reads what native code
// wrote, `inout` passes the value and reads it back, `__constref` only passes it, and a result
// is made of what the native function returns.
void testPlainData()
{
    Celsius temperature = Celsius(0.0f);
    readCelsius(temperature);
    printf("%.1f\n", temperature.degrees);
    warmCelsius(temperature);
    printf("%.1f\n", temperature.degrees);

    // The native value of `precise` is 235 tenths. Native code only reads a `__constref`
    // parameter, so the call stores nothing back, and `precise` keeps the hundredths that a
    // value made of 235 tenths would not have.
    Celsius precise = Celsius(23.57f);
    printf("%d\n", doubledTenths(precise));
    printf("%.2f\n", precise.degrees);
    printf("%.1f\n", boilingPoint().degrees);
}

// A string that native code writes is a string of its own with a copy of the bytes, and it
// replaces the string that the variable held, which is released.
void testString()
{
    String name = makeName();
    readName(name);
    printf("%s (live %d)\n", name, int(liveObjectCount()));
    rename(name);
    printf("%s (live %d)\n", name, int(liveObjectCount()));

    // The native function leaves the pointer to the bytes of `name` in place, so the string
    // that the call stores is a copy that the call made while `name` was alive.
    keepName(name);
    printf("%s (live %d)\n", name, int(liveObjectCount()));

    // A native function that does not write an `out` parameter leaves the default value of the
    // native type, which is a null pointer, and the string of a null pointer is empty.
    leaveName(name);
    printf("[%s] (live %d)\n", name, int(liveObjectCount()));
}

// The result of `nativeEcho` points into the temporary string of the argument, which stays
// alive until the call has made a string of the result.
void testResult()
{
    printf("%s (live %d)\n", echo(makeName()), int(liveObjectCount()));
    printf("after the call: live %d\n", int(liveObjectCount()));
}

// The same calls with a struct whose native value points into memory that the struct owns.
// Each text that a call stores replaces the one that the variable held, and `text` is released
// after its last use, so one text is alive at each print.
void testOwningStruct()
{
    Text text = Text("first");
    readText(text);
    showText(text);
    renameText(text);
    showText(text);

    // A native function that does not write an `out` parameter leaves the default value of the
    // native type, and `fromNativeValue` makes a text without bytes of that null pointer.
    leaveText(text);
    showBracketedText(text);

    Text echoed = echoText(Text("echoed"));
    showText(echoed);
}

// The owner of a range is an array object that only the call holds. The native function leaves
// the pointer to that array in place, so `fromNativeValue` reads the bounds from the owner,
// which is alive then and is released when the call has made the range.
void testSeparateOwner()
{
    Range range = Range(3, 8);
    inspectRange(range);
    printf("%d..%d (live %d)\n", range.low, range.high, int(liveObjectCount()));
}

// A function that `throws` returns its value and its error in one struct, which crosses as it
// is, and its by-reference parameters are converted as those of any other call. The native
// function fails before it writes its `out` parameter, so the argument is the string of the
// default native value when the error is caught.
void testThrows()
{
    String name = makeName();
    do
    {
        try readNameOrFail(false, name);
        printf("%s (live %d)\n", name, int(liveObjectCount()));
        try readNameOrFail(true, name);
        printf("not reached\n");
    }
    catch (error: StationError)
    {
        printf("error %d: [%s] (live %d)\n", int(error), name, int(liveObjectCount()));
    }
}

// A call of a method of a COM interface converts in the same way.
void testCom()
{
    IStation station = makeStation();
    Celsius temperature = Celsius(0.0f);
    station.read(temperature);
    printf("%.1f\n", temperature.degrees);
    String name = makeName();
    station.rename(name);
    printf("%s (live %d)\n", name, int(liveObjectCount()));
    station.readName(name);
    printf("%s (live %d)\n", name, int(liveObjectCount()));
    printf("%s\n", station.getSite());
    printf("%.1f\n", station.getRecord().degrees);

    // The method only reads its `__constref` parameter, so `precise` keeps its hundredths.
    Celsius precise = Celsius(23.57f);
    printf("%d\n", station.doubledTenths(precise));
    printf("%.2f\n", precise.degrees);
}

export __extern_cpp int main()
{
    // CHECK: 21.5
    // CHECK-NEXT: 22.5
    // CHECK-NEXT: 470
    // CHECK-NEXT: 23.57
    // CHECK-NEXT: 100.0
    // CHECK-NEXT: live 0
    testPlainData();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: station (live 1)
    // CHECK-NEXT: renaming station (live 1)
    // CHECK-NEXT: renamed (live 1)
    // CHECK-NEXT: keeping renamed (live 1)
    // CHECK-NEXT: renamed (live 1)
    // CHECK-NEXT: [] (live 0)
    // CHECK-NEXT: live 0
    testString();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: made (live 1)
    // CHECK-NEXT: after the call: live 0
    // CHECK-NEXT: live 0
    testResult();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: station (live 1)
    // CHECK-NEXT: renaming station (live 1)
    // CHECK-NEXT: renamed (live 1)
    // CHECK-NEXT: [] (live 1)
    // CHECK-NEXT: echoed (live 1)
    // CHECK-NEXT: live 0
    testOwningStruct();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: inspecting 3..8 (live 1)
    // CHECK-NEXT: converting (live 1)
    // CHECK-NEXT: 3..8 (live 0)
    testSeparateOwner();

    // CHECK-NEXT: online (live 1)
    // CHECK-NEXT: error 1: [] (live 0)
    // CHECK-NEXT: live 0
    testThrows();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: -4.5
    // CHECK-NEXT: station renames made (live 2)
    // CHECK-NEXT: north (live 2)
    // CHECK-NEXT: south (live 2)
    // CHECK-NEXT: roof
    // CHECK-NEXT: 38.5
    // CHECK-NEXT: 470
    // CHECK-NEXT: 23.57
    // CHECK-NEXT: live 0
    testCom();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
