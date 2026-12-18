//TEST:SIMPLE(filecheck=IR):-target hlsl -entry computeMain -stage compute -experimental-feature -dump-ir-after removeNativeMarshalDecorations
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute -experimental-feature

// A module for a shader target can have a function whose signature native code would see, and
// whose parameter type conforms to `__INativeMarshal`. Only the passes that marshal native
// calls use the conformance, and a shader target does not run them, so such a function stops
// naming the witness table of the conformance right after linking. The conversions of the
// conformance are code for the host, here code that makes an array object, which a shader
// target cannot represent. The shader does not call them, and they are removed with the
// table: the generated code does not contain them.

import slang.collections;

RWStructuredBuffer<int> outputBuffer;

// HLSL-NOT: {{getNativeOwner|getNativeValue|fromNativeValue}}
// HLSL: struct Label
// HLSL-NOT: {{getNativeOwner|getNativeValue|fromNativeValue}}
struct Label : __INativeMarshal
{
    int id;

    typealias NativeType = NativeString;

    // The owner holds the bytes that the native value points to, which exist only for a call.
    typealias NativeOwner = RuntimeArrayObject<uint8_t>;
    RuntimeArrayObject<uint8_t> getNativeOwner()
    {
        let owner = new RuntimeArrayObject<uint8_t>(2);
        owner[0] = uint8_t(65 + id);
        return owner;
    }
    static NativeString getNativeValue(RuntimeArrayObject<uint8_t> owner)
    {
        let pointer = owner.pin();
        owner.unpin();
        return reinterpret<NativeString>(pointer);
    }
    static Label fromNativeValue(NativeString nativeValue) { return Label(nativeValue.length); }

    __init(int value) { id = value; }
}

// An exported function stays in the module on every target.
//
// IR: AFTER removeNativeMarshalDecorations
// IR-NOT: NativeMarshalWitnessDecoration
// IR: func %idOf
// IR-NOT: NativeMarshalWitnessDecoration
[DllExport]
export int idOf(Label label)
{
    return label.id;
}

// A function in a generic type is a child of the generic until the program is specialized,
// which happens after the decorations have been removed.
struct Scaled<T : IInteger>
{
    [DllExport]
    static int idOf(Label label, T factor)
    {
        return label.id * factor.toInt();
    }
}

[numthreads(1, 1, 1)]
void computeMain()
{
    Label label = Label(3);
    outputBuffer[0] = idOf(label);
    outputBuffer[1] = Scaled<int>.idOf(label, 2);
}
