//TEST:SIMPLE(diag=CHECK): -target host-cpp

// The compiler records the conformance to `__INativeMarshal` on the struct that declares it,
// so only the declaration of a struct that is not generic can state the conformance. The bound
// of an associated type and the constraint of a generic parameter state no conformance, and
// are accepted.

struct Plain
{
    int value;
}

extension Plain : __INativeMarshal
//CHECK:          ^^^^^^^^^^^^^^^^ E31129
//CHECK:          ^^^^^^^^^^^^^^^^ only the declaration of a struct that is not generic can conform to '__INativeMarshal'
{
    typealias NativeType = int;
    int getNativeValue() { return value; }
    static Plain fromNativeValue(int nativeValue)
    {
        Plain result;
        result.value = nativeValue;
        return result;
    }
}

struct Wrapper<T> : __INativeMarshal
//CHECK:            ^^^^^^^^^^^^^^^^ E31129
//CHECK:            ^^^^^^^^^^^^^^^^ only the declaration of a struct that is not generic can conform to '__INativeMarshal'
{
    int value;
    typealias NativeType = int;
    int getNativeValue() { return value; }
    static Wrapper<T> fromNativeValue(int nativeValue)
    {
        Wrapper<T> result;
        result.value = nativeValue;
        return result;
    }
}

class Node : __INativeMarshal
//CHECK:     ^^^^^^^^^^^^^^^^ E31129
//CHECK:     ^^^^^^^^^^^^^^^^ only the declaration of a struct that is not generic can conform to '__INativeMarshal'
{
    int value;
    typealias NativeType = int;
    int getNativeValue() { return value; }
    static Node fromNativeValue(int nativeValue)
    {
        Node result = new Node();
        result.value = nativeValue;
        return result;
    }
}

// A struct that conforms to `IMarshalled` would conform to `__INativeMarshal` without stating
// so in its own declaration.
interface IMarshalled : __INativeMarshal
//CHECK:                ^^^^^^^^^^^^^^^^ E31129
//CHECK:                ^^^^^^^^^^^^^^^^ only the declaration of a struct that is not generic can conform to '__INativeMarshal'
{
}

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

interface IReading
{
    associatedtype Value : __INativeMarshal;
    Value read();
}

T.NativeType nativeValueOf<T : __INativeMarshal>(T value)
{
    return value.getNativeValue();
}
