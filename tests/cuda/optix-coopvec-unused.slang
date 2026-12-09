// Regression test for https://github.com/shader-slang/slang/issues/14896
//
// Having `optix_coopvec` in the target capabilities must not make code that does not use
// OptiX cooperative vectors depend on OptiX. Before the fix, the NVRTC compile enabled OptiX
// for every CUDA compile with this capability: it failed when the OptiX headers were not
// available, and otherwise pulled OptiX symbols into the PTX.

//TEST:SIMPLE(filecheck=CHECK): -target ptx -entry computeMain -stage compute -capability optix_coopvec

// CHECK-NOT: {{[Oo][Pp][Tt][Ii][Xx]}}
// CHECK: computeMain
// CHECK-NOT: {{[Oo][Pp][Tt][Ii][Xx]}}

RWStructuredBuffer<float> result;

[shader("compute")]
[numthreads(1, 1, 1)]
void computeMain()
{
    result[0] = 1.0;
}
