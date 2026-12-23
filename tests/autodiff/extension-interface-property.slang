//TEST:SIMPLE(filecheck=HLSL): -target hlsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=WGSL): -target wgsl -entry computeMain -stage compute
//TEST:SIMPLE(filecheck=SPIRV): -target spirv-asm -entry computeMain -stage compute
//TEST:COMPARE_COMPUTE(targets=all, filecheck-buffer=CHECK): -output-using-type

// Regression test: an interface property getter fulfilled by a generic extension
// goes through the witness table and must carry a lowered `IRFuncType` on its
// `IRSpecialize` entry so `checkAutoDiffUsages` (`checkIsPtrPairMethod`) does
// not dereference a null callee function type.

interface IFoo
{
    property float p { get; }
}

extension<T : IFoo> T
{
    property float p
    {
        get { return 2.0; }
    }
}

struct MyStruct : IFoo {}

[Differentiable]
float test(float x)
{
    MyStruct s;
    return s.p * x;
}

//TEST_INPUT: set outputBuffer = out ubuffer(data=[0.0 3.0], stride=4)
RWStructuredBuffer<float> outputBuffer;

// HLSL: computeMain
// WGSL: @compute
// SPIRV: OpEntryPoint

[numthreads(1, 1, 1)]
void computeMain()
{
    let diff = fwd_diff(test)(diffPair(outputBuffer[1], 1.0));
    outputBuffer[0] = diff.p;
    outputBuffer[1] = diff.d;
}

// CHECK: 6.0
// CHECK-NEXT: 2.0
