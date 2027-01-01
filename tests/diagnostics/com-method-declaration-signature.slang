//TEST:SIMPLE(diag=CHECK): -target host-cpp -entry main -stage compute

// Slang code can call every method of a `[COM]` interface through the interface, and the object
// behind it can be one that only native code implements. The declaration of a method is
// therefore where its signature is checked, by the rules of a call of native code, also when
// the program calls none of the methods, as this one does. `native-marshal-by-reference.slang`
// runs the forms that are accepted.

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

// A struct that holds a `Celsius` and is plain data otherwise.
struct Reading
{
    Celsius temperature;
    int id;
}

class Station
{
    int id;
}

interface IValue
{
    int getValue();
}

[COM("5C1F8A37-9D24-4E60-B8A1-3F7D2C6E9B15")]
interface ILog
{
    // A call converts these values, so the methods are accepted.
    void write(String text, Celsius temperature);
    Celsius read();
    String readName();
    void readBoth(out String name, inout Celsius temperature);
    void compare(__constref Celsius temperature);
    property Celsius lowest { get; }

    // A `[mutating]` method takes the address of its receiver. The receiver is the object that
    // the method is called on and no parameter that the method declares, so it is not checked.
    [mutating] void reset();

    // A struct that holds a converted type is no plain data, in any position.
    void record(Reading reading);
//CHECK: ^^^^^^ E41037
//CHECK: ^^^^^^ 'ILog.record' cannot use 'Reading' as a parameter
    Reading latest();
//CHECK:    ^^^^^^ E41037
//CHECK:    ^^^^^^ 'ILog.latest' cannot use 'Reading' as a result
    void fill(out Reading reading);
//CHECK: ^^^^ E41037
//CHECK: ^^^^ 'ILog.fill' cannot use 'Reading' as a by-reference parameter

    // A `ref` parameter is the variable of the caller itself, and a conversion gives native
    // code a copy.
    void adjust(__ref Celsius temperature);
//CHECK: ^^^^^^ E41037
//CHECK: ^^^^^^ 'ILog.adjust' cannot use 'Celsius' as a 'ref' parameter

    // A class and an ordinary interface are managed references.
    void attach(Station station);
//CHECK: ^^^^^^ E41037
//CHECK: ^^^^^^ 'ILog.attach' cannot use 'Station' as a parameter
    void show(IValue value);
//CHECK: ^^^^ E41037
//CHECK: ^^^^ 'ILog.show' cannot use 'IValue' as a parameter
}

// A class that implements a rejected method repeats the signature, which is reported once, at
// the declaration. `Gauge.level` is reported, because it is only the implementation in Slang
// code that cannot hand out a converted result.
[COM("3B7E9C52-6A14-4D80-B3F7-2C5A8E1D9046")]
interface IGauge
{
    void adjust(__ref Celsius temperature);
//CHECK: ^^^^^^ E41037
//CHECK: ^^^^^^ 'IGauge.adjust' cannot use 'Celsius' as a 'ref' parameter
    Celsius level();
}

class Gauge : IGauge
{
    void adjust(__ref Celsius temperature) {}
    Celsius level()
//CHECK:    ^^^^^ E41037
//CHECK:    ^^^^^ 'Gauge.level' cannot use 'Celsius' as a result
    {
        return Celsius.fromNativeValue(215);
    }
}

[DllImport("native", "makeLog")]
ILog makeLog();

[DllImport("native", "useGauge")]
void useGauge(IGauge gauge);

export __extern_cpp int main()
{
    ILog log = makeLog();
    useGauge(new Gauge());
    return 0;
}
