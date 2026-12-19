//TEST:COMPARE_COMPUTE(targets=cpu+vk, filecheck-buffer=CHECK):-output-using-type
//TEST:SIMPLE:-target spirv -entry computeMain -stage compute -o generic-extension-method-mangling-collision.spv
//TEST:SIMPLE:-target hlsl -entry computeMain -stage compute -o generic-extension-method-mangling-collision.compute.hlsl
//TEST:SIMPLE:-target cpp -entry computeMain -stage compute -o generic-extension-method-mangling-collision.cpp

// Regression test: a value-generic [Differentiable] extension method defined
// over two different interfaces in an imported module used to crash the
// compiler when the caller goes through fwd_diff/bwd_diff, because the
// synthesized derivative declarations for the two extensions received the
// same mangled name and were conflated at module import/IR link time.

import "generic-extension-method-mangling-collision-lib";

//TEST_INPUT:ubuffer(data=[0 0 0], stride=4):out,name=outputBuffer
RWStructuredBuffer<float> outputBuffer;

[Differentiable]
float f(no_diff S s) { return s.get<4>(); }

[numthreads(1, 1, 1)]
void computeMain(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    S s;
    outputBuffer[0] = fwd_diff(f)(s).p;
    // CHECK: 1.0
    outputBuffer[1] = fwd_diff(f)(s).d;
    // CHECK-NEXT: 0.0
    bwd_diff(f)(s, 1.0);
    outputBuffer[2] = 2.0;
    // CHECK-NEXT: 2.0
}
