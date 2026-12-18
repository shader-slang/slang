//TEST:SIMPLE(filecheck=IR):-target hlsl -entry computeMain -stage compute -dump-ir-after removeNativeMarshalDecorations
//TEST:SIMPLE(filecheck=HLSL):-target hlsl -entry computeMain -stage compute

// Shader code can use a struct that conforms to `__INativeMarshal`. Only the passes that marshal
// native calls use the conformance, and a shader target does not run them, so the struct stops
// naming the witness table right after linking. The conversions of the conformance are code for
// the host, which the shader does not call, and they are removed with the table: the generated
// code does not contain them.

RWStructuredBuffer<int> outputBuffer;

// IR: AFTER removeNativeMarshalDecorations
// IR-NOT: NativeMarshalWitnessDecoration
// IR: struct %Label
//
// HLSL-NOT: {{getNativeValue|fromNativeValue}}
// HLSL: struct Label
// HLSL-NOT: {{getNativeValue|fromNativeValue}}
struct Label : __INativeMarshal
{
    int id;

    typealias NativeType = NativeString;
    NativeString getNativeValue() { return "label"; }
    static Label fromNativeValue(NativeString nativeValue) { return Label(nativeValue.length); }

    __init(int value) { id = value; }
}

[numthreads(1, 1, 1)]
void computeMain()
{
    Label label = Label(3);
    outputBuffer[0] = label.id;
}
