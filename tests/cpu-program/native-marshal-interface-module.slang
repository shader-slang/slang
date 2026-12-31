// A module that defines a struct that conforms to `__INativeMarshal`, for
// `native-marshal-interface-import.slang` to import.

module "native-marshal-interface-module";

// A temperature that native code sees as a whole number of tenths of a degree.
public struct Celsius : __INativeMarshal
{
    public float degrees;

    public typealias NativeType = int;
    public typealias NativeOwner = Celsius;
    public Celsius getNativeOwner() { return this; }
    public static int getNativeValue(Celsius owner) { return int(owner.degrees * 10.0f); }
    public static Celsius fromNativeValue(int nativeValue)
    {
        Celsius result;
        result.degrees = float(nativeValue) / 10.0f;
        return result;
    }
}
