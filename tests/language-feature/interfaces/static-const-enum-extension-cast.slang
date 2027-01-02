//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -entry computeMain -stage compute
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// Regression test: casting an enum `static const` interface requirement fulfilled by a
// generic extension (whose initializer does not fold in the front end) must keep the
// witness-table entry's `IRSpecialize` typed so `lowerEnumType` does not dereference a
// null operand type.

enum MaskEnum : uint
{
    None = 0,
    A = 1,
}

interface IMasked
{
    static const MaskEnum Mask;
}

interface IHasA {}

extension<T : IMasked> T where optional T : IHasA
{
    static const MaskEnum Mask = (T is IHasA) ? MaskEnum.A : MaskEnum.None;
}

struct WithA : IMasked, IHasA {}
struct WithoutA : IMasked {}

enum ColorEnum : int
{
    Red = 7,
    Blue = 9,
}

interface IColored
{
    static const ColorEnum Color;
}

extension<T : IColored> T
{
    static ColorEnum computeColor() { return ColorEnum.Red; }
    static const ColorEnum Color = computeColor();
}

struct ColoredStruct : IColored {}

enum FlagEnum : bool
{
    Off = false,
    On = true,
}

interface IFlagged
{
    static const FlagEnum Flag;
}

extension<T : IFlagged> T where optional T : IHasA
{
    static const FlagEnum Flag = (T is IHasA) ? FlagEnum.On : FlagEnum.Off;
}

struct FlaggedWithA : IFlagged, IHasA {}
struct FlaggedWithoutA : IFlagged {}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0 0 0 0 0 0 0 0 0 0], stride=4)
RWStructuredBuffer<uint> outputBuffer;

// HLSL: computeMain
// WGSL: @compute
// SPIRV: OpEntryPoint

[numthreads(1, 1, 1)]
void computeMain()
{
    outputBuffer[0] = uint(WithA.Mask);
    outputBuffer[1] = (uint)WithA.Mask;
    outputBuffer[2] = uint(int(WithA.Mask));

    outputBuffer[3] = uint(WithoutA.Mask);
    outputBuffer[4] = (uint)WithoutA.Mask;
    outputBuffer[5] = uint(int(WithoutA.Mask));

    outputBuffer[6] = uint(ColoredStruct.Color);
    outputBuffer[7] = uint((int)ColoredStruct.Color);

    outputBuffer[8] = uint(FlaggedWithA.Flag);
    outputBuffer[9] = uint(FlaggedWithoutA.Flag);
}

// CHECK: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 1
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 0
// CHECK-NEXT: 7
// CHECK-NEXT: 7
// CHECK-NEXT: 1
// CHECK-NEXT: 0
