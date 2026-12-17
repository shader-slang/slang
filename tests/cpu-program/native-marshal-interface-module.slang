// A module that defines a struct that conforms to `__INativeMarshal`, for
// `native-marshal-interface-import.slang` to import.

module "native-marshal-interface-module";

// A temperature that native code sees as a whole number of tenths of a degree.
public struct Celsius : __INativeMarshal
{
    public float degrees;

    public typealias NativeType = int;
    public int getNativeValue() { return int(degrees * 10.0f); }
    public __init(int nativeValue) { degrees = float(nativeValue) / 10.0f; }
}
