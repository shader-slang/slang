// Regression test: an interface property setter fulfilled by a generic extension
// goes through the witness table and must carry a lowered `IRFuncType` on its
// `IRSpecialize` entry so `findCallArgumentParameterType` recognizes the `this`
// parameter as writable instead of emitting spurious E41016 uninitialized-use
// warnings.
//
// This test is exhaustive (no `non-exhaustive`): the absence of `//CHECK:`
// annotations asserts that compiling this entry point emits zero diagnostics.

//TEST:SIMPLE(diag=CHECK,exit-code=0): -target hlsl -entry csMain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target wgsl -entry csMain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv-asm -entry csMain -stage compute
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target hlsl -entry csMain -stage compute -minimum-slang-optimization
//TEST:SIMPLE(diag=CHECK,exit-code=0): -target spirv-asm -entry csMain -stage compute -minimum-slang-optimization

interface IFoo
{
    property float p { get; set; }
}

extension<T : IFoo> T
{
    property float p
    {
        get { return 2.0; }
        set { }
    }
}

struct MyStruct : IFoo
{
    float v;
}

interface IBar
{
    [mutating]
    void setV(float x);
    property float p { get; set; }
}

extension<T : IBar> T
{
    property float p
    {
        get { return 2.0; }
        set { setV(newValue); }
    }
}

struct MyBarStruct : IBar
{
    float v;

    [mutating]
    void setV(float x)
    {
        v = x;
    }
}

float testEmptySetter()
{
    MyStruct s;
    s.p = 1.0;
    return s.v;
}

float testMutatingSetter()
{
    MyBarStruct s;
    s.p = 1.0;
    return s.v;
}

[shader("compute")]
[numthreads(1, 1, 1)]
void csMain(RWStructuredBuffer<float> outBuf)
{
    outBuf[0] = testEmptySetter() + testMutatingSetter();
}
