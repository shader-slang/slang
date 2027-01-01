//TEST:EXECUTABLE(filecheck=CHECK):-experimental-feature

// Checks the forms of an `__INativeMarshal` conformance that go beyond the declaration of a
// struct that is not generic: the declaration of a generic struct, an extension of a struct,
// an extension of a generic struct that another module declares, `ArrayList<T>`, and a struct
// that conforms through an interface which inherits from `__INativeMarshal`. The conformance of
// the list has an owner that holds memory which the list does not have, and the test checks
// that this memory is alive while native code runs and freed afterwards.
//
// `native-marshal-interface.slang` covers the conversions themselves.

import slang.collections;

// Returns the number of class instances and array objects that are alive.
int64_t liveObjectCount()
{
    __intrinsic_asm "slang_getLiveObjectCount()";
}

// A value with a tag, which native code sees as the value alone. The declaration of the
// generic struct states the conformance.
struct Tagged<T> : __INativeMarshal
{
    T value;
    int tag;

    __init(T value, int tag)
    {
        this.value = value;
        this.tag = tag;
    }

    typealias NativeType = T;
    typealias NativeOwner = T;
    T getNativeOwner() { return value; }
    static T getNativeValue(T owner) { return owner; }
    static Tagged<T> fromNativeValue(T nativeValue) { return Tagged<T>(nativeValue, 100); }
}

// A length, which native code sees as a whole number of millimeters.
struct Meters
{
    float value;
}

// An extension states the conformance of the struct.
extension Meters : __INativeMarshal
{
    typealias NativeType = int;
    typealias NativeOwner = Meters;
    Meters getNativeOwner() { return this; }
    static int getNativeValue(Meters owner) { return int(owner.value * 1000.0f); }
    static Meters fromNativeValue(int nativeValue)
    {
        Meters result;
        result.value = float(nativeValue) / 1000.0f;
        return result;
    }
}

// What native code sees of a list: a pointer to the first element and the number of elements.
struct NativeSpan<T>
{
    Ptr<T> data;
    int count;
}

// An extension states the conformance of a generic struct of another module. The extension has
// no access to the array of the list, so the owner is an array object with a copy of the
// elements, which exists only for the time of one call.
extension<T> ArrayList<T> : __INativeMarshal
{
    typealias NativeType = NativeSpan<T>;
    typealias NativeOwner = RuntimeArrayObject<T>;

    RuntimeArrayObject<T> getNativeOwner()
    {
        let owner = new RuntimeArrayObject<T>(count);
        for (int i = 0; i < count; i++)
            owner[i] = this[i];
        return owner;
    }

    // The pointer is valid for as long as `owner` is alive, although the array object is no
    // longer pinned when the function returns.
    static NativeSpan<T> getNativeValue(RuntimeArrayObject<T> owner)
    {
        NativeSpan<T> span;
        span.data = owner.pin();
        owner.unpin();
        span.count = owner.getCount();
        return span;
    }

    static ArrayList<T> fromNativeValue(NativeSpan<T> nativeValue)
    {
        ArrayList<T> list;
        for (int i = 0; i < nativeValue.count; i++)
            list.append(nativeValue.data[i]);
        return list;
    }
}

// An interface whose conforming types all conform to `__INativeMarshal`.
interface IUnit : __INativeMarshal
{
    static int unitsPerBase();
}

// A mass, which native code sees as a whole number of grams. The struct states its conformance
// to `IUnit`, and conforms to `__INativeMarshal` through it.
struct Kilograms : IUnit
{
    float value;

    static int unitsPerBase() { return 1000; }

    typealias NativeType = int;
    typealias NativeOwner = Kilograms;
    Kilograms getNativeOwner() { return this; }
    static int getNativeValue(Kilograms owner)
    {
        return int(owner.value * float(unitsPerBase()));
    }
    static Kilograms fromNativeValue(int nativeValue)
    {
        Kilograms result;
        result.value = float(nativeValue) / float(unitsPerBase());
        return result;
    }
}

// Native code that receives the native value of a `Tagged<int>`.
[DllExport]
export int nativeDouble(int value)
{
    return value * 2;
}

[DllImport("", "nativeDouble")]
int doubleOf(Tagged<int> value);

// A function for native code, which passes a `float`.
[DllExport]
export float taggedSum(Tagged<float> value)
{
    return value.value + float(value.tag);
}

[DllImport("", "taggedSum")]
float taggedSumOfNative(float value);

// Native code that receives the native value of a `Meters`.
[DllExport]
export int nativeMillimeters(int millimeters)
{
    return millimeters;
}

[DllImport("", "nativeMillimeters")]
int millimetersOf(Meters length);

// A function for native code, which passes a number of millimeters.
[DllExport]
export float metersOf(Meters length)
{
    return length.value;
}

[DllImport("", "metersOf")]
float metersOfMillimeters(int millimeters);

// Native code that receives the native value of a `Kilograms`.
[DllExport]
export int nativeGrams(int grams)
{
    return grams;
}

[DllImport("", "nativeGrams")]
int gramsOf(Kilograms mass);

// A function for native code, which passes a number of grams.
[DllExport]
export float kilogramsOf(Kilograms mass)
{
    return mass.value;
}

[DllImport("", "kilogramsOf")]
float kilogramsOfGrams(int grams);

// Native code that adds up the elements it is given, and prints the live count, which shows
// that the owner of the caller's list is alive while the function runs.
[DllExport]
export float nativeSum(NativeSpan<float> span)
{
    float sum = 0.0f;
    for (int i = 0; i < span.count; i++)
        sum += span.data[i];
    printf("summing %d elements (live %d)\n", span.count, int(liveObjectCount()));
    return sum;
}

[DllImport("", "nativeSum")]
float sumOf(ArrayList<float> values);

// A function for native code, which passes a pointer and a count. The parameter is a list of
// its own with a copy of the elements.
[DllExport]
export int countAbove(ArrayList<int> values, int limit)
{
    int result = 0;
    for (int i = 0; i < values.count; i++)
    {
        if (values[i] > limit)
            result++;
    }
    return result;
}

[DllImport("", "countAbove")]
int countAboveOfNative(NativeSpan<int> values, int limit);

// A COM interface whose method takes a struct that conforms by an extension.
[COM("5E2F8C41-9B3A-4D76-A1E0-7C4B6D2F9A13")]
interface IMeter
{
    int centimetersOf(Meters length);
}

class Ruler : IMeter
{
    int centimetersOf(Meters length) { return int(length.value * 100.0f); }
}

// A COM interface whose method takes a list and a generic struct.
[COM("B7A3D915-4E6C-4F28-8D51-3A9C0E7B2F64")]
interface ISurveyor
{
    float total(ArrayList<float> lengths, Tagged<int> scale);
}

class Surveyor : ISurveyor
{
    float total(ArrayList<float> lengths, Tagged<int> scale)
    {
        float sum = 0.0f;
        for (int i = 0; i < lengths.count; i++)
            sum += lengths[i];
        printf("totalling (live %d)\n", int(liveObjectCount()));
        return sum * float(scale.value);
    }
}

// Makes a `Ruler`. The caller cannot tell which class implements the interface, so its calls
// go through the methods of the interface.
void makeMeter(out IMeter meter)
{
    meter = new Ruler();
}

// Makes a `Surveyor`, for the same reason.
void makeSurveyor(out ISurveyor surveyor)
{
    surveyor = new Surveyor();
}

ArrayList<float> makeLengths()
{
    ArrayList<float> lengths;
    lengths.append(1.5f);
    lengths.append(2.0f);
    lengths.append(4.0f);
    return lengths;
}

// The declaration of a generic struct states the conformance: the import passes the value of
// the `Tagged<int>`, and the export makes a `Tagged<float>` with the tag 100.
void testGenericStruct()
{
    printf("%d\n", doubleOf(Tagged<int>(21, 7)));
    printf("%.1f\n", taggedSumOfNative(0.5f));
}

// An extension states the conformance of `Meters`.
void testExtension()
{
    Meters length;
    length.value = 1.25f;
    printf("%d\n", millimetersOf(length));
    printf("%.3f\n", metersOfMillimeters(2500));
}

// `Kilograms` conforms through `IUnit`, and a call finds that conformance as it finds one that
// the struct states itself.
void testInheritedConformance()
{
    Kilograms mass;
    mass.value = 2.5f;
    printf("%d\n", gramsOf(mass));
    printf("%.2f\n", kilogramsOfGrams(750));
}

// An extension states the conformance of `ArrayList<T>`. The owner of the argument is a second
// array object, which is alive while the native function runs and freed when it has returned.
// The export makes a list of the pointer and the count that it is given.
void testGenericExtension()
{
    ArrayList<float> lengths = makeLengths();
    printf("before the call: live %d\n", int(liveObjectCount()));
    printf("%.1f\n", sumOf(lengths));
    printf("after the call: live %d, %d elements\n", int(liveObjectCount()), lengths.count);

    let numbers = new RuntimeArrayObject<int>(4);
    for (int i = 0; i < 4; i++)
        numbers[i] = i * 10;
    NativeSpan<int> span;
    span.data = numbers.pin();
    span.count = numbers.getCount();
    printf("%d\n", countAboveOfNative(span, 5));
    numbers.unpin();
}

// A method of a COM interface takes a struct that conforms by an extension.
void testComExtension()
{
    IMeter meter;
    makeMeter(meter);
    Meters length;
    length.value = 0.75f;
    printf("%d\n", meter.centimetersOf(length));
}

// A method of a COM interface takes a list and a generic struct. Three objects are alive while
// the method `total` runs: the surveyor, the owner of the caller's list, and the array of the
// list that the method makes of the pointer and the count. The caller's list is a temporary
// whose last use is the call that gets its owner, so its array is freed before the method
// runs.
void testComGeneric()
{
    ISurveyor surveyor;
    makeSurveyor(surveyor);
    printf("%.1f\n", surveyor.total(makeLengths(), Tagged<int>(2, 0)));
}

export __extern_cpp int main()
{
    // CHECK: 42
    // CHECK-NEXT: 100.5
    testGenericStruct();

    // CHECK-NEXT: 1250
    // CHECK-NEXT: 2.500
    testExtension();

    // CHECK-NEXT: 2500
    // CHECK-NEXT: 0.75
    testInheritedConformance();

    // CHECK-NEXT: before the call: live 1
    // CHECK-NEXT: summing 3 elements (live 2)
    // CHECK-NEXT: 7.5
    // CHECK-NEXT: after the call: live 1, 3 elements
    // CHECK-NEXT: 3
    // CHECK-NEXT: live 0
    testGenericExtension();
    printf("live %d\n", int(liveObjectCount()));

    // CHECK-NEXT: 75
    testComExtension();

    // CHECK-NEXT: totalling (live 3)
    // CHECK-NEXT: 15.0
    // CHECK-NEXT: live 0
    testComGeneric();
    printf("live %d\n", int(liveObjectCount()));
    return 0;
}
